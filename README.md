# Terykons

<p align="center"><img src="terykons/docs/img/screen-logo.png" width="240" alt="Terykons' logo: five terricons in ink, the name under them"></p>

**A polyphonic synthesizer firmware for the M-VAVE FM-1, on the sound engines of Mutable Instruments' Plaits,
with an echo and the reverb of Mutable Instruments' Beads.**

Up to four voices, each its own engine, played from the FM-1's keys with velocity, over MIDI or by a 64-step
sequencer, shaped by an envelope, moved by an LFO and played through an echo in time with the tempo and Beads'
reverb, all on the FM-1's own panel and screen.

<p align="center"><img src="terykons/docs/img/readme-playing.png" width="480" alt="Terykons on the FM-1's screen: a chord on CHORDS, its sound page with its knobs, CHORD just turned"></p>

[Українська версія](README.uk.md) · [The manual](terykons/docs/MANUAL.md)

---

Current version **1.16.0**: the whole code gone through. The arpeggiator no longer plays the notes of a pause all at once, a rare stuck note is gone, SEQ held erases every step it passes, and the FM-1 follows a clock that jumps. SEL, GLO or ARP held with another button does only what that button does. There is room again for the next versions. New in 1.15: live recording can keep your timing. GLO's K4, **QUANTIZE**, at ON puts a note on the nearest step, as before; at OFF the note stays where you played it, and how far that is from the step becomes the step's MICRO. Notes from a MIDI keyboard are placed the moment they come, even while the screen is busy. New in 1.14: hold **FX** on any page and LIVE is there: mutes and solos on the keys, the beat cut, looped or stopped like a tape while a key is held, a filter, space and heat for the whole mix. Sounds are picked by kind (BASS, LEAD, PAD, KICK, HAT ...), synths are squares and drums discs, and the FM-1 switches on without a click. New in 1.13: the selected track stands large at the top left of every page, and turning SELECT shows its card over the whole screen. **SEQ + REC** clears a track, **HOME + REC** a pattern, at once; REC kept down for a second takes the sound too, and HOME + SEQ brings everything back. New in 1.12: scales and chords on ARP's page KEYS, one of ten scales on the white keys and a whole chord under each. New in 1.11: Euclidean rhythms on ARP's page EUCLID, and FLAM in a step's RATCHET, a soft hit just before the loud one. New in 1.10: the sound to Bluetooth headphones or a speaker, on GLO's page BT AUDIO, 0.15 to 0.3 s late: to listen by. Since 1.9.1 it installs straight over Skiff and FMini-1. New in 1.9: `OCT-` and `OCT+` turn a menu's pages, back and on; the octave is theirs on HOME, and with `EDIT` held on every page. New in 1.8: the same sound for less of the processor. New in 1.7: music in six styles, a demo and a whole song in each. On [the site](https://gravkode.github.io/gravkode-fm1/en/): a manual as a PDF, the Academy with sixty lessons, four packs of music. Everything you saved loads as before. [What is new](terykons/docs/RELEASE_1.16.0.md)

Since 1.6: Ableton Link. The FM-1 shares one tempo, one beat and start and stop with Ableton Live, music apps on a phone and other FM-1s: over the USB cable, your Wi-Fi or a network of its own. Turn it on in GLO, on the **LINK** page; it is off until you do. The firmware as a whole is under the GPL-3.0 since 1.6. [How](terykons/docs/MANUAL.md#link-glo-again) · [1.6.0](terykons/docs/RELEASE_1.6.0.md)

What every version brought: [the releases](https://github.com/gravkode/gravkode-fm1/releases), and the notes
`RELEASE_*.md` in [terykons/docs](terykons/docs).

<p align="center"><img src="terykons/docs/img/seq-playing.gif" width="490" alt="One bar playing, in the simulator: HOME's terricons, and step mode's grid of all eight tracks"> <img src="terykons/docs/img/sound-dials.gif" width="240" alt="The sound page's knobs easing to their values, in the simulator"></p>

<p align="center"><img src="terykons/docs/img/seq-notes.gif" width="490" alt="SEQ again, one bar playing, in the simulator: S1's notes as a piano roll, and D1's steps a page a row"> <img src="terykons/docs/img/fx-lake.gif" width="240" alt="The effect's pages playing, in the simulator: the terricons and the mine across a pond, mirrored in it, the notes dropping in, the echoes and the tail's rings"></p>

## What it does

- **Plaits' engines,** 21 for the synth tracks and its bass drum, snare and hi-hat for the drum tracks: virtual analog, waveshaping, 2-operator FM, granular formants, additive, wavetables,
  chords, speech, swarms, filtered noise, particles, inharmonic strings, modal resonators,
  and the eight of Plaits 1.2: virtual analog with a filter, phase distortion, three banks of 6-operator FM (DX7
  patches), wave terrains, a string machine and chiptune. Each with Plaits' own TIMBRE, MORPH and HARMONICS, and an
  icon of its own, drawn by code, that moves with them.
- **An effect:** HALL, Beads' reverb (AMOUNT, TIME, TONE, DIFFUSE, MOD); ECHO, a delay in time with the tempo
  (AMOUNT, a note value from 1/32 to 1/2, FEEDBACK); both coloured by Beads' four media (digital to dirty tape). Its
  pages show it as rings on a lake under the terricons.
- **The whole mix finished:** saturation (MASTER), a compressor that keeps the loudness (GLUE) and a three-band EQ,
  with a pressure gauge and the curve on the screen.
- **A sequencer of eight tracks:** four synth tracks (S1–S4), each its own engine and sound, voices (the four shared
  out: MONO, POLY or none), and four drum tracks (D1–D4), each a kick, snare or hi-hat of Plaits' (two models each)
  with four pages of knobs (TUNE, DECAY, TONE; the kick's PUNCH, SWEEP, DRIVE; CLICK and COLOR; LEVEL, ACCENT, HOLD), in a voice of its own. Each its steps: 64 in four pages of 16, played on the white keys like a TR, a length of 1 to 64 each
  (polymeters), notes and chords with their velocity and length; sixteen patterns, switched at the pattern's end, chained, arranged into a song of up to 64 rows (each its repeats and mutes, recorded live too), copied and pasted, each with the song's sounds, mixer, effect and tempo or its own (HOME + SEQ undoes a clear, its sound too, a paste, a step off, a take, an erase or the sound a preset replaced);
  the song's tempo (tap it on the TEMPO page's keys), each track's swing; live recording, on the grid or as played (QUANTIZE), and step recording; MIDI clock out and in (it follows one); each track's notes
  on its MIDI channel (1–8); parameter locks on the steps (in step mode, on the knob's page), with or without a note,
  the knobs' moves recorded live (REC held); a step's own sound, any preset of any engine (a step held, PRESET);
  a step's own condition, micro-timing, ratchet or flam, and slide; fills while SEL is held; a track varied by chance (RANDOM); hits spread evenly, 3 over 8 or 5 over 16 (EUCLID).
- **Scales and chords on the keys** (ARP's KEYS page): one of ten scales on the white keys, the black ones silent; a chord under each key,
  from a triad to a minor ninth, each synth track its own; a step's note goes along the scale.
- **LIVE** (hold FX), for the stage: over any page, mutes and solos on the keys, all the drums out or everything back in
  with one button; four ways to cut the beat, two loops, a reverse and a tape stop while a key is held; one knob each for the cut, a
  filter, space and heat.
- **Sounds by kind:** 195 factory sounds, picked with PRESET among BASS, LEAD, PAD, PLUCK, KEYS, SYNTH and FX, a drum
  track's among KICK, SNARE, HAT and OPEN HAT, your own under MINE.
- **An arpeggiator** on each synth track (ARP): six modes, a note value in time, 1–4 octaves, GATE and HOLD; the keys,
  MIDI in and the sequencer's chords through it, its notes out over MIDI; saved with the sound.
- **Polyphony:** up to four voices (POLY), or one, the last note (MONO); UNISON plays each note on 2 to 4 of a track's
  voices, detuned and spread across the stereo.
- **Character** on each synth track: a drive (WARM, TUBE, TAPE, DIRTY) that keeps the level and stays clean on high
  notes (it works at twice the sample rate), an analogue drift, and a sub-oscillator one or two octaves down.
- **Velocity** from the FM-1's keys (or a fixed one); their pressure opens the filter and goes out as polyphonic
  aftertouch.
- **An envelope** (attack, decay, sustain, release, a straight or a curved fall) and **an LFO** to TIMBRE, MORPH, pitch or the filter on each synth track,
  saved with its sound, lockable on the steps.
- **Filters:** each synth track's own, a state-variable filter (LP, BP, HP) or one of three low-pass models (LADDER,
  ACID, DIRTY), its cutoff moved by the envelope, the LFO, the note, locked on a step; and a DJ-style filter on every
  track in the mixer (low-pass to high-pass on one knob).
- **Settings that stay** across a power cycle and a firmware update, and **a backup** of everything over USB: the
  patterns, the song, the user sounds and the settings as files (the site's companion page: all in one zip, or one at a time).
- **MIDI** in over USB, TRS and Bluetooth, out over USB and Bluetooth, each track on a channel of its choosing (GLO's MIDI page); controllers in
  (CUTOFF, RESONANCE, the envelope, the LFO, the OSC knobs, VOL, PAN, SEND), pitch bend, pressure and the sustain
  pedal, controllers recorded as locks while recording live; and both ways
  over **Bluetooth** with a computer or a phone (GLO's BT page, off as it comes); **the mix to Bluetooth headphones**
  or a speaker (GLO's BT AUDIO page, off at every power-on); the FM-1 is
  also a **USB sound card**: the mix on inputs 1-2 and each track on its own input, 3 to 10 (a multitrack in a DAW)
  (on a Mac, the DAW's Mic Mode Standard, not Voice Isolation: the manual, section 10).
- **Two-core voice rendering** and a **DEBUG page** showing average/peak load, worker timing, audio xruns and voice cuts.
- **A web installer** (Chrome or Edge), and the stock firmware back from the same page.

## The screen and its pages

<p align="center"><img src="terykons/docs/img/readme-pages.png" width="488" alt="Eight pages, each but HOME under its button's tabs, the open one filled: HOME (the terricons and the mine at night), OSC (FOLD, ASYMMETRY, CURVE, LEVEL; the first four of its eight tabs: OSC, SHAPE, FILTER, FLT MOD), MOD (LFO RATE, DEPTH, DEST, CUTOFF), ENV (its curve; ATTACK, DECAY, RELEASE, SUSTAIN), HALL (AMOUNT, TIME, TONE, DIFFUSE), ECHO (AMOUNT, TIME as a note value, FEEDBACK, HALL), GLO (VOICES, VELOCITY, METRONOME, the identity; the first five of its nine tabs: GLO, MIDI, USB, BT, BT AUDIO) and ARP (the arp's ladder, MODE, RATE, OCTAVES, GATE)"></p>

<p align="center"><img src="terykons/docs/img/readme-icons.png" width="560" alt="The engines' poster: the 21 synth engines and the six drums, each with an icon in its own colour and its name"></p>

| Button | Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- | --- |
| HOME | HOME (the terricons) | TEMPO (30 to 300 BPM) | SWING (50 to 75 %) | LENGTH (1 to 64 steps) | SPEED |
| HOME again | TEMPO (its knobs shown; any key taps the tempo) | TEMPO | SWING | LENGTH | SPEED |
| HOME again | PATTERN: this pattern's own, or the song's (OWN, SONG) | SOUND | MIXER | EFFECT (+MASTER: MASTER, GLUE and EQ too) | TEMPO |
| HOME again | SONG: the patterns in order, each row its repeats and mutes; PLAY there plays it, REC records it; HOME again: back | PATTERN | REPEAT | AT END (LOOP, STOP) | MOVE |
| FX held (or HOME + SEL, to stay) | LIVE: white keys 1–8 mute the tracks, black 1–8 solo them; white 9–12 CUT 1–4, 13, 14 LOOP 1/8 and 1/16, 15 REVERSE, 16 TAPE STOP while held; OCT- the drums out, OCT+ all back in | CUT (how fine) | FILTER (the whole mix) | SPACE (HALL and ECHO) | HEAT (DRIVE and WARMTH) |
| EDIT | OSC, then the sound's other pages: the engine's own, then those below (EDIT again; held with SELECT: a jump) | TIMBRE | MORPH | HARMONICS | LEVEL |
| EDIT on | FILTER (a synth track's) | CUTOFF (19 Hz to 19.9 kHz) | RESONANCE | TYPE (LP, BP, HP, LADDER, ACID, DIRTY) | ENV AMT |
| EDIT on | FLT MOD | ENV AMT (-50 to +50: the envelope on the cutoff) | KEY TRACK (0 to 100 %) | VEL | CUTOFF |
| EDIT on | CHARACTER | DRIVE | TYPE (WARM, TUBE, TAPE, DIRTY) | DRIFT | SUB |
| EDIT on | SUB | LEVEL | WAVE (SINE, TRIANGLE, SQUARE) | OCTAVE (-1, -2) | DRIVE |
| EDIT on | UNISON | UNISON (OFF, 2, 3, 4) | DETUNE | SPREAD | VOICES |
| EDIT on | OUTPUT | TUNE (25 semitones either way) | LEVEL | AUX MIX | CUTOFF |
| EDIT, a drum track | DRUM | TUNE | DECAY | TONE | LEVEL |
| EDIT on | SHAPE: a kick; a snare; a hi-hat | PUNCH; SNAPPY; NOISE | SWEEP; DRIVE; DRIVE | DRIVE; DRIVE OUT; DRIVE OUT | LEVEL |
| EDIT on | CLICK | CLICK | COLOR (400 Hz to 10 kHz) | BODY (snares), CLEAN (HI-HAT) | LEVEL |
| EDIT on | OUTPUT | LEVEL | ACCENT | HOLD (OFF, ON) | CLICK |
| LFO | MOD (the synth track's) | LFO RATE (0.05 to 20 Hz) | LFO DEPTH | LFO DEST (TIMBRE, MORPH, PITCH, CUTOFF) | CUTOFF |
| ENV | ENV (the synth track's) | ATTACK (0 to 2 s) | DECAY (0 to 2 s, to SUSTAIN) | RELEASE (0 to 4 s) | SUSTAIN |
| ENV again | ENV 2 | SUSTAIN (0 to 100 %) | CURVE (LIN, EXP) | RANGE (LONG, SHORT: a tenth) | RELEASE |
| GLO | GLO | VOICES, the track's (OFF, MONO, 2, 3, 4; four in all) | VELOCITY (ON, OFF) | METRONOME (OFF, REC, COUNT) | QUANTIZE: a note recorded live on its step, or where it was played (ON, OFF) |
| GLO again | MIDI | CHANNEL: the track's (OFF, 1 to 16) | IN (SELECTED, CHANNELS) | CLOCK (OFF, IN, OUT, IN+OUT) | next page |
| GLO again | USB | The computer's inputs: the mix on 1-2, each track on its own, 3 to 10 (no knob) | — | — | next page |
| GLO again | BT | Bluetooth MIDI (OFF, ON) | — | — | next page |
| GLO again | BT AUDIO | The mix to Bluetooth headphones or a speaker (OFF, ON) | PICK: a remembered device, a found one, SEARCH | CONNECT: right connects or searches, left disconnects or forgets | next page |
| GLO again | LINK | Ableton Link (OFF, ON) | OVER: USB CABLE, WI-FI, OWN WI-FI | — | next page |
| GLO again | SCREEN | THEME: the screen's colours (AMBER MONO as it comes, TEAL, AMBER, CYAN, ICE, GREEN, LIME, VIOLET, PINK, RED, MONO) | SKY: the sky of HOME, LIVE and FX (DAY, NIGHT) | — | next page |
| GLO again | DEMOS | LOAD: what K2 has picked, into empty patterns | PICK: all the demos, or one song (into an empty SONG) | UPDATE: new demos for old ones left as they came | next page |
| GLO again | DEBUG | one/two cores | reset peaks/counters | MHZ: the CPU from the next start (360, 396; SAVE) | the last: back to the left |
| FX | HALL | AMOUNT (into the reverb) | TIME (the tail) | TONE (dark to bright) | DIFFUSE |
| FX again | TAPE | QUALITY (DIGITAL, VINTAGE, CLEAN TAPE, DIRTY TAPE) | DIFFUSE | MOD (the tail's movement) | HALL |
| FX again | ECHO | AMOUNT (into the echo) | TIME (1/32 to 1/2, triplets and dotted, at the tempo) | FEEDBACK | HALL |
| FX again | MASTER | DRIVE | WARMTH | MIX | GAIN |
| FX again | GLUE | GLUE (how hard the compressor holds) | ATTACK (0.1 to 30 ms) | RELEASE (0.1 to 1.2 s, AUTO) | MIX |
| FX again | EQ | LOW (120 Hz) | MID | HIGH (7 kHz), each ±12 dB | MID FREQ (200 Hz to 5 kHz) |
| ARP | ARP | MODE (OFF, UP, DOWN, UP-DOWN, RANDOM, AS PLAYED, CHORD) | RATE (1/32 to 1/2, at the tempo) | OCTAVES (1 to 4) | GATE |
| ARP again | ARP 2 | GATE (5 to 100 %) | HOLD (OFF, ON) | — | RATE |
| ARP again | RANDOM (a drum track's ARP at once) | NOTES (a drum's HITS) | VELOCITY | SOUND (TIMBRE, MORPH, CUTOFF as locks) | ROLL (another throw) |
| ARP again | EUCLID | HITS (0: the track as it was) | STEPS (the round they are spread over) | ROTATE | ACCENT (all but a round's first softer) |
| ARP again, a synth track | KEYS | ROOT (C to B) | SCALE (OFF, ten scales, on the white keys) | CHORD (what one key plays: OFF, TRIAD to MINOR 9) | VOICES |
| SEL | MIXER | VOL (the selected track's fader) | SEND (how much of it goes into the effect) | RETURN (HALL's AMOUNT); white keys 1–8 mute the tracks, black keys 1–8 solo them | PAN |
| SEL again | PAN | PAN: the selected track's place (L50 to C to R50) | WIDTH (a synth track's) | —; the keys mute and solo, as on the mixer | VOL |
| SEL again | FILTER | FILTER: the selected track's (centre OFF; left LP, its cutoff down; right HP, up) | RESONANCE | —; the keys mute and solo, as on the mixer | VOL |
| SEL again | SIDECHAIN | SOURCE | DEPTH | THRESH | RELEASE |
| SEL again | SC TIME | ATTACK | RELEASE | RATIO | DEPTH |
| SEQ | SEQ | TEMPO | SWING | LENGTH | SPEED |
| SEQ, a step held, then EDIT | the step's own | MICRO (-50 to +50 % of a 16th) | RATCHET (OFF, FLAM, X2, X3, X4, X6, X8) | COND | SLIDE |
| EDIT | 6-OP FM • OP | LEVEL | COARSE | FINE | OP 1–6 |

**6-OP FM** opens in QUICK (9 pages). Hold EDIT and turn K4 right for DEEP (18 pages) or left for QUICK.

SELECT picks the track (S1–S4, D1–D4; on SONG, the row) the keys, ALGO, PRESET, OSC, VOICES and the steps are for: its card fills the screen for a moment, and its name stands at the left of the header; ALGO picks its
engine (on a drum track: bass drum, snare, hi-hat), OCT- and OCT+ the octave (-2 to +2; on a page with tabs they turn the pages, EDIT held gives the octave there), MASTER the volume, SAVE
stores the settings and pattern, EDIT opens the sound's pages. Sound pages include the engine's extra controls and OUTPUT (tune, level, AUX mix);
PRESET browses the sounds by kind, factory and your own (OCT-/+ another kind, HOME + SEQ puts the sound back); with a step held, the step's own sound.
Hold SAVE for the 64 user slots (four pages, OCT-/+); SELECT picks the sound's name, a place of Donetsk oblast; a white key saves or replaces that slot once they show (let go with nothing chosen, the settings are saved). A queued preset
is written after stopping and releasing the notes; wait for PRESET SAVED before powering off. SEQ turns step mode on (the white keys are the steps; hold one and turn K1..K3 for its note,
velocity, duration; on another page, EDIT's, LFO, ENV or the mixer's, step mode stays on and a step held locks the
knob turned, SEQ blinking there and four squares in the header, SEQ back to the grid; the black keys 1–8 the tracks; OCT- / OCT+ the pages; SEQ held and a step: the length; SEQ again:
the selected track alone, a synth track's notes as a piano roll, a drum's 64 steps; a third time: out; held 0.4 s,
SEQ and EDIT show what they do held), PLAY
starts and stops, REC (stopped) records notes and chords step by step; with SEQ held it clears the track, with HOME held the pattern, kept down the sound too. HOME held with a white key or with K4, picks the
pattern (playing: at the pattern's end). The tabs under the header show the open button's pages, the one you are on filled; its button is lit; held, SELECT jumps through them. PLAY flashes green on the beat. SEL opens
the mixer from every page, again PAN (each track's place from left to right), again FILTER (each track's filter), again SIDECHAIN and SC TIME, again back. The effect takes nothing in with both AMOUNTs at 0; once its tails have died away it is
off, and costs nothing then.

DEBUG keeps two-core mode on by default. One or two cores and the resets are temporary; MHZ is kept by SAVE. Heavy FX settings can
still trigger voice cuts above 90% of an audio block; the smoothed CPU meter can hide short peaks. See
[the measured results](terykons/docs/DUAL_CORE_RESULTS.md) and [the debug guide](terykons/docs/DUAL_CORE_DEBUG.md).

## The engines

K1 TIMBRE, K2 MORPH, K3 HARMONICS (shown with engine-specific names); in ALGO's order (Plaits' own; its KICK, SNARE and HI-HAT are the drum tracks'):

| # | Engine | TIMBRE | MORPH | HARMONICS |
| --- | --- | --- | --- | --- |
| 1 | ANALOG | Pulse to square to sync | Triangle to saw to notch | Detune |
| 2 | WAVESHAPE | Folding | Asymmetry | Shaper curve |
| 3 | FM 2-OP | Index | Feedback | Ratio |
| 4 | GRAIN | Formant | Formant width | Formant ratio |
| 5 | ADDITIVE | Strongest harmonic | Bump shape | Number of bumps |
| 6 | WAVETABLE | Row | Column | Bank |
| 7 | CHORDS | Inversion | Waveform | Chord |
| 8 | SPEECH | Species | Phoneme or word part | Vowels, then words |
| 9 | SWARM | Density | Grain length | Pitch randomness |
| 10 | NOISE | Clock | Resonance | Low, band, high-pass |
| 11 | PARTICLE | Density | Reverb to band-pass | Randomness |
| 12 | STRING | Excitation | Decay | Material |
| 13 | MODAL | Excitation | Decay | Material |
| 14 | VA VCF | Cutoff | Waveform, sub | Resonance |
| 15 | PHASE DIST | Amount | Asymmetry | Frequency |
| 16 | 6-OP FM 1 | Brightness | Envelope times | Patch: basses, synths |
| 17 | 6-OP FM 2 | Brightness | Envelope times | Patch: keys, plucks, percussion |
| 18 | 6-OP FM 3 | Brightness | Envelope times | Patch: organs, pads, strings, brass |
| 19 | TERRAIN | Path radius | Path offset | Terrain |
| 20 | STRING MCH | Chorus, filter | Waveform | Chord |
| 21 | CHIPTUNE | Inversion, or an arpeggio | Pulse width, sync | Chord |

A note plays an engine as Plaits' trigger would: most engines sound while the note is held; STRING and MODAL are
struck, then keep sounding; the drums, the 6-OP FM banks, SPEECH's words and PARTICLE take each note as a gate. The
manual has the details: [terykons/docs/MANUAL.md](terykons/docs/MANUAL.md).

## Install

In Chrome or Edge, open [https://gravkode.github.io/gravkode-fm1/install/](https://gravkode.github.io/gravkode-fm1/install/), connect the FM-1 by USB (a data cable)
and press Install. The page also leads to [The Firmware Hub](https://thefirmwarehub.com/?q=terykons), which installs the same release. The site also has the manual and Terykons in the browser, played with the mouse or the keyboard.

From a build of your own: `python3 terykons/site/build.py --out terykons/build/site --pkg
terykons/build/terykons-1.16.0.fwsc --version 1.16.0`, then `python3 terykons/site/serve.py terykons/build/site`
and `http://127.0.0.1:8000/install/`.

The same page writes M-VAVE's stock firmware back. Installing is at your own risk.

Terykons does not read other firmwares' projects, sounds or samples. It keeps its own in the FM-1's flash, where it
can write over what another firmware saved there: keep that with the other firmware's own tools first. Before you
install another firmware, the site's companion page keeps Terykons' patterns, sounds and settings as files.

## Build

Terykons is an app on fm1-base (`base/`, a git submodule, with felucca-bsp inside it as `base/bsp`): clone it with
its submodules. It builds with fm1-base's `tools/build.py`: JieLi's toolchain (Linux x86-64; on macOS it runs in
Docker), JieLi's AC79 SDK and Python with Pillow.

```bash
git clone --recursive https://github.com/gravkode/gravkode-fm1
export JIELI_TOOLCHAIN="$HOME/.jieli/toolchain" AC79_SDK="$HOME/fw-AC79_AIoT_SDK"
python3 base/tools/build.py terykons --release 1.16.0  # terykons/build/terykons-1.16.0.fwsc
python3 base/tools/build.py terykons --host             # the simulator, for the tests:
python3 terykons/tests/run_all.py                       # every test that needs no FM-1
python3 base/tools/build.py terykons --web              # the browser emulator (Emscripten)
```

`python3 terykons/tests/run_all.py` runs every test that needs no FM-1, in about half a minute: the simulator's scripts
(`terykons/tests/*.txt`, what each checks in its first lines), the sequencer, the flash bank, the sound on one core and on
two, patterns saved by fourteen versions from 0.45 to 1.15. More in [terykons/README.md](terykons/README.md).

## The repository

| Path | What |
| --- | --- |
| `terykons/` | Terykons: the app (`app.c` and its parts in `app/`), its DSP (`dsp/`: Plaits' engines per voice, the effect, the mixer), its voices and modulation (`synth/`), the sequencer (`seq/`), Plaits, Beads' reverb and the other vendored code (`vendor/`), tests, docs, the site's page |
| `base/` | fm1-base (a submodule: [gravkode/fm1-base](https://github.com/gravkode/fm1-base), branch `terykons`: Charles Vestal's, with Terykons' few changes on top): the FM-1 platform, the simulator, the emulator, the installer, the build ([base/README.md](base/README.md)); felucca-bsp inside it, `base/bsp` ([gravkode/felucca-bsp](https://github.com/gravkode/felucca-bsp), branch `terykons`) |
| `tools/` | Terykons' own: `uac_check.py` and `uac_record.swift` (USB audio checked frame by frame on a Mac), `grav_debug.py` (the DEBUG counters over USB) |

## Credits and licences

- Built on **fm1-base** by Charles Vestal and **felucca-bsp** by Leo Kuroshita (Hügelton Instruments), MPL-2.0;
  see [base/CREDITS.md](base/CREDITS.md) and [base/LICENSING.md](base/LICENSING.md).
- Sound engines: **Mutable Instruments Plaits**; reverb and tape: **Mutable Instruments Beads**; their library **stmlib**; by
  Émilie Gillet, MIT License ([terykons/vendor/plaits/LICENSE](terykons/vendor/plaits/LICENSE),
  [terykons/vendor/beads/LICENSE](terykons/vendor/beads/LICENSE)); what else is vendored and under which licence:
  [terykons/vendor/README.md](terykons/vendor/README.md).
- Wi-Fi and **Ableton Link** in fm1-base are by Henri David; Link follows the source of Ableton's own library
  (Copyright 2016 Ableton AG) and is GPL-3.0-only.
- **The firmware as a whole: GPL-3.0-only** ([LICENSE](LICENSE)), because its Link is. Terykons' own files stay under
  MPL-2.0, each as its first line says ([LICENSES/MPL-2.0.txt](LICENSES/MPL-2.0.txt)).

M-VAVE and FM-1 are trademarks of their owners, Ableton and Link of Ableton AG. Terykons is not affiliated with M-VAVE,
Mutable Instruments or Ableton.
