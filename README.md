# Terykons

<p align="center"><img src="terykons/docs/img/screen-logo.png" width="240" alt="Terykons' logo: five terricons in ink, the name under them"></p>

**A polyphonic synthesizer firmware for the M-VAVE FM-1, on all 24 sound engines of Mutable Instruments' Plaits,
with an echo and the reverb of Mutable Instruments' Beads.**

Up to four voices, each its own engine, played from the FM-1's keys with velocity, over MIDI or by a 64-step
sequencer, shaped by an envelope, moved by an LFO and played through an echo in time with the tempo and Beads'
reverb, all on the FM-1's own panel and screen.

<p align="center"><img src="terykons/docs/img/readme-playing.png" width="480" alt="Terykons on the FM-1's screen: a chord on CHORDS, its sound page with its knobs, CHORD just turned"></p>

[Українська версія](README.uk.md) · [The manual](terykons/docs/MANUAL.md)

---

Current version **1.6.0**: Ableton Link. The FM-1 shares one tempo, one beat and start and stop with Ableton Live, music apps on a phone and other FM-1s: over the USB cable, your Wi-Fi or a network of its own. Turn it on in GLO, on the new **LINK** page. It is off until you do, and everything plays as before. The firmware as a whole is under the GPL-3.0 from this version. [How](terykons/docs/MANUAL.md#link-glo-again) · [1.6.0](terykons/docs/RELEASE_1.6.0.md)

1.5.0: songs. HOME a fourth time opens **SONG**, a list of up to 64 rows: a pattern, how many times it plays and the tracks muted in it. Press white keys to add patterns in order, PLAY plays them from the row you choose, and REC records a song as you play it live. It is saved by itself and goes into the computer's backup. [How](terykons/docs/MANUAL.md#song-home-a-fourth-time) · [1.5.0](terykons/docs/RELEASE_1.5.0.md)

1.4.0: the whole mix, finished on the FM-1. FX has two new pages. **GLUE** is a compressor that makes drums, bass and synths sit together and keeps the loudness; **EQ** has LOW, MID and HIGH, with the curve on the screen. Until you turn them, everything sounds as before. [How](terykons/docs/MANUAL.md#glue-eq-fx) · [1.4.0](terykons/docs/RELEASE_1.4.0.md)

1.3.0: patterns with sounds of their own. HOME a third time opens **PATTERN**, where four knobs give the pattern playing its own **SOUND**, **MIXER**, **EFFECT** and **TEMPO**. It starts as what you hear, comes in on the pattern's first step and is saved, copied and undone with it. The song's sounds return with the next pattern. [How](terykons/docs/MANUAL.md#pattern-home-a-third-time) · [1.3.0](terykons/docs/RELEASE_1.3.0.md)

1.2.0, for steps that breathe. **MICRO** moves a step sooner or later, **RATCHET** repeats its notes 2 to 8 times. **FILL**: put a break on steps of its own and hold SEL to bring it in. **RANDOM**, ARP's new third page, varies a track's notes, velocities and sound by as much as you turn, and gives them back at 0. [How](terykons/docs/MANUAL.md#parameter-locks) · [1.2.0](terykons/docs/RELEASE_1.2.0.md)

1.1.1, two fixes. A LIVE scene now keeps its values when the pattern, a preset or a fader changes under it. Saving settings or a pattern no longer interrupts a computer that plays or records through the FM-1. [1.1.1](terykons/docs/RELEASE_1.1.1.md)

1.1.0: open LIVE with **HOME + SEL**. Capture two scenes and turn K1 to morph between them. Shape the mix with four assignable macros and recall four mute groups from the keys. Back up settings before upgrading. [LIVE guide](terykons/docs/MANUAL.md#live) · [1.1.0](terykons/docs/RELEASE_1.1.0.md)

1.0.0, the first full release. Recording the tracks over USB no longer freezes on dense patterns, and they keep their voices: one is taken only when the FM-1 really falls behind. The tempo of a MIDI clock coming in is right (128 no longer shows as 127), and ECHO keeps to it. For the first two the sound is made one block ahead, 5.8 ms more from a key to its sound. Patterns, sounds and settings are saved as in 0.90. The mixer shows levels and peak holds. ENV and FILTER preview the sound as you turn a knob. Hold EDIT and turn PRESET to jump between engines. The firmware now has 33,936 bytes of free SRAM. [1.0.0](terykons/docs/RELEASE_1.0.0.md)

0.90.0. The first release candidate for 1.0: reliability only, nothing new to learn. What ten older versions saved, from 0.45 to 0.77, is checked to load as they read it; 34 simulated hours of random playing found no memory error; the FM-1 played a chain of patterns for three hours without a restart or a break in the sound. The manual is checked against the code in both languages. In the browser for every step (SEQ held, PRESET), OCT- and OCT+ act on the browser again. A silent voice gets a track's new engine when it next plays, with the same sound, so fewer are built at once at a pattern's change. [0.90.0](terykons/docs/RELEASE_0.90.0.md)

0.77.0. The sequencer at hand: copy a step (hold it, OCT-) and paste it on others (OCT+), copy a whole track to another (SEQ + OCT-, then OCT+ twice), double a track with its steps and locks (SEQ + K3), and reload a pattern as it was last saved (HOME + EDIT twice). Stopped, the settings save themselves; a chain of patterns survives stopping and a restart, and REC stays on a page whose knobs it records. [0.77.0](terykons/docs/RELEASE_0.77.0.md)

0.76.0. MIDI controllers in: a controller or a DAW turns the FM-1's knobs (CC 74 CUTOFF, 71 RESONANCE, 1 LFO DEPTH and more), and recording live writes them into the pattern as locks. Pitch bend bends by up to 2 semitones, the sustain pedal holds notes, and pressure (aftertouch, or the FM-1's own keys pressed harder) opens the filter. 3.9 KB more RAM is free for what comes next. [0.76.0](terykons/docs/RELEASE_0.76.0.md)

0.75.0. The factory banks gain character, and there is a fifth demo. Club, Warm and Industrial sounds now bring their own drive, drift, sub, unison and filter model. ACID TECHNO, Black Gold, is in pattern 5: a dark acid line at 134 BPM. On an FM-1 that ran Terykons before, GLO → DEMOS → K1 puts it into an empty pattern. [0.75.0](terykons/docs/RELEASE_0.75.0.md)

0.74.0. Ready for firmware catalogs: Terykons has an identity of its own (FM-1_879), one no other firmware uses, and its repository carries the card the hubs read. The sound is unchanged, and the computer still sees the same FM-1. [0.74.0](terykons/docs/RELEASE_0.74.0.md)

0.73.0. Cleaner drive: DRIVE on CHARACTER and on MASTER now works at twice the sample rate, so high notes driven hard stay free of digital grit, at the same level. Turn DRIVE on EDIT → CHARACTER or on FX → MASTER. [0.73.0](terykons/docs/RELEASE_0.73.0.md)

0.72.0. Drive, drift and a sub-oscillator on every synth track, unison of up to four voices and three new filter models: LADDER, ACID and DIRTY. Find them on EDIT after FLT MOD and on FILTER's TYPE. [0.72.0](terykons/docs/RELEASE_0.72.0.md)

0.70.0. Fuller bass and kicks, smoother FM highs and less low-end buildup in Hall. Turn K4 on HOME for SPEED or on MASTER for HALL. [0.70.0](terykons/docs/RELEASE_0.70.0.md)

0.69.0. Per-track sidechain compression, six-page QUICK editing for 6-OP FM and four controls per page where available. Hold HOME and turn K4 to switch patterns. [0.69.0](terykons/docs/RELEASE_0.69.0.md)

0.67.0. More headroom for eight tracks, smoother volume changes and a peak load indicator. [0.67.0](terykons/docs/RELEASE_0.67.0.md)

0.66.0. Four demos in patterns 1–4 (Club, Ambient, Electro, Hard Techno), stereo saturation on FX → MASTER and smoother terricon motion. [0.66.0](terykons/docs/RELEASE_0.66.0.md)

0.65.0. Club, Warm and Industrial add 96 factory sounds. Turn PRESET and look for C, W and I after the original four sounds on each engine. CLUB replaces HOUSE in the demo list. On an existing instrument, turn K1 on GLO’s DEMOS page to load missing demos into unused slots. Saved patterns stay in place. [0.65.0](terykons/docs/RELEASE_0.65.0.md)

0.64.0: its own name and its own words: a Mac's apps showed the FM-1's USB MIDI port as Felucca (or as whatever had run on it when the Mac first saw it); the FM-1 now gives the computer a serial number of its own and comes as Terykons FM-1, MIDI and sound alike (in Ableton, tick the new port's Track and Sync once). SPEECH has a sixth word bank, TERYKONS (UKRAINE, WIN, GRAVCODE, DEVELOPMENT), by WORD BANK 6, and ELECTRO's robot says UKRAINE ... WIN and GRAVCODE DEVELOPMENT in its first bar, a pass each; the other five demos and every sound saved before are as they were. 0.63.0: Bluetooth MIDI: a computer or a phone plays the FM-1 without a cable and gets its notes and its clock. GLO's new BT page turns it on with K1 (off as it comes; SAVE keeps it), the FM-1 shows as Terykons and four digits among Bluetooth MIDI devices, and every message goes over USB and Bluetooth alike; macOS and iOS connect without pairing. Room was made for it first: 39.6 KB of RAM freed, so with the radio built in 45.7 KB is free where 0.62.0 had 16. The demos ELECTRO and HOUSE are rebuilt. Fixed on the way: two steps pressed with fingers overlapping (the first went off again), a long note on a slow track ending at once, swing falling on the wrong 16ths after a pattern of odd length, a queued pattern's first notes at the old tempo, a cleared track keeping its locks, a 6-OP patch breaking after its voice had rested, the last two CPU bars on an engine's splash wiped by its icon, and sounds saved by 0.37 to 0.51 refused since 0.58. Everything saved before sounds as it did; the other four demos are sample for sample as on 0.62.0. 0.62.0: conditions and slides: a step held in step mode takes a condition on ALGO (a chance from 95 % to 5 %, a ratio from 1:2 to 8:8, the first pass or every other) and a SLIDE on K4, its locks reached gliding over 1 to 64 steps. SEQ held and a knob turned locks every step of the track at once, one lock however long the track, and SEQ held with PRESET gives the track a sound for the whole pattern. A step that locks without a note changes only what it locks. Each track has a SPEED (1/16, 1/8, 1/4, 1/2: SEQ held, K3), so a 64-step track can last 32 bars, and a pattern holds 16 step sounds instead of 8. FLT MOD's K3, VEL, opens a synth track's filter with the velocity; the PAN page's K2, WIDTH, spreads a synth track in stereo (mono-safe, OFF as before). The knobs show a 6-OP patch, a SPEECH bank and its word by name; SELECT's list of tracks shows each one's load, and ALGO's splash an engine's weight. Everything saved before sounds as it did; the six demos are sample for sample as on 0.61.0. 0.61.0: body and clean: a drum's CLICK page has a K3 now. On a snare it is BODY: SNAPPY trades the drum for the snares' noise, so a snappy snare had almost no drum left; BODY gives it back (half at 50, all at 100) with the snares as loud. On HI HAT it is CLEAN: the 808's VCA overdrives half of the wave and puts a fizz over the whole top; CLEAN makes it linear, the fizz gone and the hat as loud. The kit's hats come brighter and clean (TONE 85, CLEAN 100: at 70 a hi-hat's band sat at 2.7 kHz and clanged). Both are part of the drum's sound, kept in a preset and the settings, and lock on a step; at 0, as everything saved before loads, the drums sound as they did. 0.60.0: the click: a drum track's new CLICK page (EDIT after SHAPE). CLICK puts a short burst of noise over every hit, past the kick's TONE filter, so a deep, dark kick gets an attack that cuts through; COLOR sets its pitch, from 400 Hz (a knock) to 10 kHz (a tick). It is part of the drum's sound, kept in a preset and the settings, and locks on a step; at CLICK 0, as everything saved before loads, the drums sound as they did. 0.59.0: short times: ENV 2's K3, RANGE, makes a synth track's envelope ten times shorter (SHORT: ATTACK and DECAY up to 200 ms in steps of 2 ms, RELEASE up to 400 ms), for ticks, clicks and tight plucks; LONG is as before. ENV's knobs show the times in ms. RANGE is part of the sound, kept in a preset and the settings, and locks on a step; everything saved before sounds as it did. 0.58.1: UNDO of a pasted demo brings the tempo and the effect back as they were before the paste (the pattern came back, the demo's tempo stayed); REDO brings the demo's again. 0.58.0: the envelope whole: ENV again opens ENV 2, each synth track's SUSTAIN (0 to 100 %; 70 as it was fixed before) and CURVE (LIN as before, or EXP: the decay and the release fall by a factor, as a plucked string does). SUSTAIN 0 with EXP makes a pluck, and with the filter's ENV AMT up an acid line. Both are part of the sound, kept in a preset and the settings, and lock on a step; sounds, settings and patterns saved before sound as they did. 0.57.0: demos: a new FM-1 starts with six patterns in 1 to 6, each another style with a tempo and an effect of its own: DUB TECHNO, HYPNOTIC TECHNO, BREAKBEAT, ELECTRO, HOUSE and AMBIENT. Every note of the first five plays a step's sound of its own and their filters move a lock a note, so they sound as made whatever sounds the tracks have. GLO's new DEMOS page puts those missing into the empty patterns, never over yours. A demo's tempo and its HALL and ECHO become the song's as it comes in; turned while it plays, the demo keeps them. A queued pattern's step sounds are ready from its first step. 0.56.0: the code put in order, nothing heard or seen changed: the app's one 8700-line file is now thirty parts in `terykons/app/`, each about one thing (the state, the sound, the controls, the screen); split, they built the same firmware byte for byte. The comments lost their bare version marks, and the mixer's three strips share their code (640 bytes less flash, the screens the same to the pixel). 0.55.0: sturdier and lighter: HOME + SEQ undoes more: a step turned off, a take recorded (all of it, from its first note), an erase while recording, and the sound a preset replaced (UNDO S1 SOUND). SEQ held while recording erases after 300 ms, not 150. SAVE held and let go with nothing chosen saves the settings, as a tap does (a page or a name chosen and no slot: PRESET NOT SAVED). Tap tempo needs three even taps; a chord is one: notes played on TEMPO by mistake leave the tempo alone. SEQ held and a white key outside step mode sets the length from step 1's page again. A long message fills the bottom band. Faster: the effect runs ECHO and HALL each only while used (ECHO alone in about a fifth of the time, the sound the same to the bit); MIDI clock no longer splits the render; the load, MIDI in and the volume redraw the bottom band alone; the fonts take 34 KB less flash. 0.54.0: hints: SEQ or EDIT held for 0.4 s shows what it does held, in a frame over the page (and says it to a screen reader): SEQ a white key the LENGTH, REC the track cleared, K2 every track's swing, and what letting go does; EDIT a white key its step's locks cleared, SELECT the sound's pages, and where the locks are. SEQ held and a white key sets the LENGTH on every page now, not only in step mode. 0.53.0: locks in step mode: SEQ's step mode stays on every page, so on the knob's page (EDIT, LFO, ENV, SEL) the white keys are still the steps: hold one and turn a knob to lock it, tap one to put it on or off (LOCK mode on EDIT is gone; a padlock gave way to four squares in the header, and SEQ blinks there). More knobs lock: the filter's RESONANCE and TYPE, FLT MOD's ENV AMT and KEY TRACK, the mixer's PAN, FILTER and RESONANCE (the mixer's keys always mute and solo: hold a step, then SEL). Recording live, hold REC and turn a knob to record it as locks; without REC the knob only changes the sound. Clearing a step's locks, or tapping a locked step off, is undone by HOME + SEQ. A pattern with the new locks loses its locks on an older Terykons. 0.52.0: filters: each synth track has its own after its engine (EDIT's FILTER: CUTOFF, RESONANCE, LP, BP or HP; FLT MOD: the envelope's share and key tracking), moved by its envelope, by the LFO (LFO DEST CUTOFF) and locked on a step; and the mixer has one on every track (SEL a third time, FILTER), a DJ knob each, centre off, left low-pass, right high-pass, with its resonance: the drums' filter. Open or off, they are not run and the sound is as before. 0.51.0: a step's own sound: hold a step (LOCK mode or step mode; 0.53: step mode) and turn PRESET, and the step plays the sound you pick, another engine's too, until the track's next step: the browser opens for the step, OWN SOUND first; heard while held; OCT- puts it back; saved with the pattern, up to eight sounds in one. While such a step is held, the sound pages show its sound: its engine, its pages as the tabs, its knobs and their locks over them, its name in the bottom band. 0.50.0: the pages as tabs: under the header the pages of the open page's button side by side, the one you are on filled (a 6-OP FM's 57 in a window, 21/57); the button lit steady instead of blinking at a speed for each page; GLO, FX and ARP as EDIT: a tap the next of their pages, held with SELECT a jump to any; EDIT blinks while LOCK mode is on, on every page; FX and ARP half lit while on. 0.49.0: against losing work: ALGO turned away and back brings an engine's extra controls back, and its preset; SAVE and a white key save only once the slots show; HOME + REC (clear) and HOME + OCT+ (paste) ask first and act when pressed again, and HOME + SEQ undoes the last clear or paste (again: redo); a padlock in the header while LOCK mode is on. 0.48.0: the sounds named after Donetsk oblast: every factory sound after a town, a settlement or a village (OLHYNKA, KRAMATORSK, MAKIIVKA ...), and SAVE held, SELECT picks the name of the sound you save from 145 places, AMVROSIIVKA to ZUHRES. SEQ tapped while recording no longer ends it; a step's K3 is DURATION; the terricons' page is HOME everywhere; SEL comes back to step mode and to the track's sound page. 0.47.0: the effect's pages (HALL, TAPE, ECHO) redrawn as HOME: a pond in the mining town, by night or by day as SKY has it, the drums' terricons on the far bank and the synths' on the shore, the headframe far off with its sheaves turning, all of it mirrored in the water, the effect's rings on it. AMBER MONO is the first theme now, and the one it comes with. 0.46.0: HOME redrawn, a Donbas mining town at night: the terricons in two rows, the drums behind, the synths in front, bigger, a headframe whose sheaves turn as the song plays, a winding house with its windows lit, a ribbon of light in the sky. HOME is home now (the terricons, TEMPO), EDIT the sound (its pages; held 0.4 s: LOCK). AMBER MONO, a theme that turns the whole screen into one amber; SKY is DAY or NIGHT. A backup and a librarian over USB: the patterns, the user sounds and the settings as files on a computer (the site's companion page), all in one zip or one at a time. DEBUG's K3: the CPU at 396 MHz from the next start, for a heavy patch. 0.45.0: Terykons on today's fm1-base (December 2026, a submodule in `base/`), with what the
platform gained since October: fixes for the newer FM-1s, the USB, the second core, TRS MIDI. USB audio is always the
ten channels now (the mix on 1-2, each track on 3 to 10; the STEREO / MULTI switch gone), still on the computer's
clock; the sound and the pages are as in 0.44. Installed from the site: [https://gravkode.github.io/gravkode-fm1/install/](https://gravkode.github.io/gravkode-fm1/install/). 0.44.1: the newer FM-1s (sold since autumn 2026, the M-VAVE logo under the screen) work:
SAVE keeps everything and updates start (their UC25HQ80 flash chip is known now), and the screen gets M-VAVE's own
setup (no more washed-out colours or a blank screen). 0.44.0: the show: left playing untouched (30 s, GLO's SCREEN K3 SHOW), the whole screen
becomes a picture of the music, a row of terricons a step going back to the horizon, the peaks where notes begin;
a button or a knob ends it. 0.43.1: the logo at power-on without the teal sun behind the terricons. 0.43.0: panning: SEL again from the mixer opens PAN, and K1 places the selected track from
full left to full right (L50, C, R50), a pan pot and a left and right meter for each track; the centre sounds as
before. 0.42.2: MULTI's work for the computer runs on the second core, after each block's sound (0.42.1
took 16 % of the first and a heavy patch broke up); its ten inputs at a fixed level with 6 dB of headroom (a hot drum
stays clean), the FM-1 alone on them (not the computer's playback through it). 0.42.1: MULTI for a DAW: the ten
inputs come on the computer's clock (the FM-1's runs 0.045 % fast, and 0.42.0's recordings broke every few seconds),
with a deeper buffer for a busy FM-1, and the computer's sound through the FM-1 as in STEREO. 0.42.0:
multitrack over USB: GLO's USB page (GLO three times), K1 AUDIO at MULTI, and a
computer records the mix on its inputs 1-2 and each of the eight tracks on an input of its own, 3 to 10 (a multitrack
in Ableton, say); STEREO as before. 0.41.1: a chain takes each pattern once, and stopping ends it. 0.41.0: chains: HOME held, several
patterns one after another (1, 2, 3): played in that order, round. 0.40.0: patterns copied, pasted and cleared, as on Elektron's machines: HOME held with OCT-
(copy), OCT+ (paste) or REC (clear). 0.39.0: a MIDI page on GLO (GLO again): each track's MIDI channel (1 to 16, or OFF), IN
(the selected track from any channel, or each track from its own) and CLOCK (OFF, IN, OUT, IN+OUT). 0.38.0: tap tempo: on the TEMPO page (HOME from HOME's terricons) every key taps it, the last
four beats averaged. 0.37.0: each synth track has its own envelope (ENV) and LFO (MOD), part of its sound: a user
preset keeps them, and ATTACK, DECAY, RELEASE, LFO RATE and LFO DEPTH can be locked on a step. 0.36.2: HOME from HOME's
terricons shows TEMPO, SWING and LENGTH as knobs on a page of their own (TEMPO), HOME again the sound's pages. 0.36.1: the logo at power-on stays about two seconds, the version under it. 0.36: GRAV CODE is
Terykons now: its name on the screen, over USB and in the package
(`terykons-0.36.0.fwsc`), and a logo at power-on, five terricons before a teal sun; settings, presets and patterns
carry on as they were. 0.35: parameter locks: EDIT turns on LOCK mode, the white keys the selected track's steps
on every page; hold a step and turn a knob (OSC's, a drum's DRUM and SHAPE, the mixer's VOL and SEND) to lock it on
that step; a step off can lock alone, without a note; recording live, the knobs' moves are recorded as locks. 0.34:
an arpeggiator on ARP, each synth track's, part of its sound: UP, DOWN, UP-DOWN,
RANDOM, AS PLAYED or CHORD, at a note value in time with the song, over 1 to 4 octaves, with GATE and HOLD; the keys,
MIDI in and the sequencer's chord steps play through it. 0.33: the effect's pages show what it does, a lake at night under HOME's terricons: each note
sent into the effect drops a ring, ECHO's repeats follow it in time, HALL's tail ripples on; the knobs small, in the
bottom band. 0.32: the effect is HALL (Beads' reverb, with its TIME, TONE, DIFFUSE and MOD), TAPE (Beads' four media
colouring it) and ECHO (a delay in time with the tempo); Beads' grains, FREEZE and SEED are gone. 0.31: SEQ pressed again shows the selected track alone: a synth track's notes as a piano
roll, a drum track's 64 steps a page a row; a tap on SAVE lights the white keys first to last. 0.30.2: HOME's sky
NIGHT as it comes, by day a light blue one. 0.30: the header names the selected track's engine; step mode's grid
bigger, its bottom band one line. HOME is the song at a glance: a ridge of eight terricons, a track each,
flat-topped, terraced and gullied as the Donbas has them, bending with each track's own sound in its engine's way,
under a sky (GLO's SCREEN, K2 SKY): by day the sun flaring at each kick and clouds drifting at the tempo's pace, by
night a shimmering crescent moon and stars coming and going, flashing at the hi-hats. Step mode's rows in the
tracks' colours, its knobs at the top; every engine's icon a neon picture in its own colour, inside its box. Before
it: 0.27, the presets' browser on PRESET and the mixer's VOL its own fader; 0.26, the mixer on SEL (levels, sends,
mutes, solos); 0.25, recording finished and the colours chosen on GLO; 0.24, live recording. HOME advances pages;
hold HOME and turn SELECT to jump.
[All sound controls](terykons/docs/MANUAL.md#advanced-sound-pages).

<p align="center"><img src="terykons/docs/img/seq-playing.gif" width="490" alt="One bar playing, in the simulator: HOME's terricons, and step mode's grid of all eight tracks"> <img src="terykons/docs/img/sound-dials.gif" width="240" alt="The sound page's knobs easing to their values, in the simulator"></p>

<p align="center"><img src="terykons/docs/img/seq-notes.gif" width="490" alt="SEQ again, one bar playing, in the simulator: S1's notes as a piano roll, and D1's steps a page a row"> <img src="terykons/docs/img/fx-lake.gif" width="240" alt="The effect's pages playing, in the simulator: the terricons and the mine across a pond, mirrored in it, the notes dropping in, the echoes and the tail's rings"></p>

## What it does

- **24 engines from Plaits:** virtual analog, waveshaping, 2-operator FM, granular formants, additive, wavetables,
  chords, speech, swarms, filtered noise, particles, inharmonic strings, modal resonators, bass drum, snare, hi-hat,
  and the eight of Plaits 1.2: virtual analog with a filter, phase distortion, three banks of 6-operator FM (DX7
  patches), wave terrains, a string machine and chiptune. Each with Plaits' own TIMBRE, MORPH and HARMONICS, and an
  icon of its own, drawn by code, that moves with them.
- **An effect:** HALL, Beads' reverb (AMOUNT, TIME, TONE, DIFFUSE, MOD); ECHO, a delay in time with the tempo
  (AMOUNT, a note value from 1/32 to 1/2, FEEDBACK); both coloured by Beads' four media (digital to dirty tape). Its
  pages show it as rings on a lake under the terricons.
- **The whole mix finished:** saturation (MASTER), a compressor that keeps the loudness (GLUE) and a three-band EQ,
  with a pressure gauge and the curve on the screen.
- **A show** for the screen: left playing untouched, the whole screen becomes a picture of the music, a row of
  terricons a step going back to the horizon under HOME's sky.
- **A sequencer of eight tracks:** four synth tracks (S1–S4), each its own engine and sound, voices (the four shared
  out: MONO, POLY or none), and four drum tracks (D1–D4), each a kick, snare or hi-hat of Plaits' (two models each)
  with six knobs (TUNE, DECAY, TONE; the kick's PUNCH, SWEEP, DRIVE), in a voice of its own. Each its steps: 64 in four pages of 16, played on the white keys like a TR, a length of 1 to 64 each
  (polymeters), notes and chords with their velocity and length; sixteen patterns, switched at the pattern's end, chained, arranged into a song of up to 64 rows (each its repeats and mutes, recorded live too), copied and pasted, each with the song's sounds, mixer, effect and tempo or its own (HOME + SEQ undoes a clear, a paste, a step off, a take, an erase or the sound a preset replaced);
  the song's tempo (tap it on the TEMPO page's keys), each pattern's swing; step recording, MIDI clock out and in (it follows one); each track's notes
  on its MIDI channel (1–8); parameter locks on the steps (in step mode, on the knob's page), with or without a note,
  the knobs' moves recorded live (REC held); a step's own sound, any preset of any engine (a step held, PRESET);
  a step's own condition, micro-timing, ratchet and slide; fills while SEL is held; a track varied by chance (RANDOM).
- **An arpeggiator** on each synth track (ARP): six modes, a note value in time, 1–4 octaves, GATE and HOLD; the keys,
  MIDI in and the sequencer's chords through it, its notes out over MIDI; saved with the sound.
- **Polyphony:** up to four voices (POLY), or one with legato (MONO); UNISON plays each note on 2 to 4 of a track's
  voices, detuned and spread across the stereo.
- **Character** on each synth track: a drive (WARM, TUBE, TAPE, DIRTY) that keeps the level and stays clean on high
  notes (it works at twice the sample rate), an analogue drift, and a sub-oscillator one or two octaves down.
- **Velocity** from the FM-1's keys (or a fixed one); their pressure opens the filter and goes out as polyphonic
  aftertouch.
- **An envelope** (attack, decay, release) and **an LFO** to TIMBRE, MORPH, pitch or the filter on each synth track,
  saved with its sound, lockable on the steps.
- **Filters:** each synth track's own, a state-variable filter (LP, BP, HP) or one of three low-pass models (LADDER,
  ACID, DIRTY), its cutoff moved by the envelope, the LFO, the note, locked on a step; and a DJ-style filter on every
  track in the mixer (low-pass to high-pass on one knob).
- **Settings that stay** across a power cycle and a firmware update, and **a backup** of everything over USB: the
  patterns, the user sounds and the settings as files (the site's companion page: all in one zip, or one at a time).
- **MIDI** in over USB and TRS, out over USB, each track on a channel of its choosing (GLO's MIDI page); controllers in
  (CUTOFF, RESONANCE, the envelope, the LFO, the OSC knobs, VOL, PAN, SEND), pitch bend, pressure and the sustain
  pedal, controllers recorded as locks while recording live; and both ways
  over **Bluetooth** with a computer or a phone (GLO's BT page, off as it comes); the FM-1 is
  also a **USB sound card**: the mix on inputs 1-2 and each track on its own input, 3 to 10 (a multitrack in a DAW)
  (on a Mac, the DAW's Mic Mode Standard, not Voice Isolation: the manual, section 10).
- **Two-core voice rendering** and a **DEBUG page** showing average/peak load, worker timing, audio xruns and voice cuts.
- **A web installer** (Chrome or Edge), and the stock firmware back from the same page.

## The screen and its pages

<p align="center"><img src="terykons/docs/img/readme-pages.png" width="488" alt="Eight pages, each but HOME under its button's tabs, the open one filled: HOME (the terricons and the mine at night), OSC (FOLD, ASYMMETRY, CURVE; tabs OSC, SHAPE, FILTER, FLT MOD, OUTPUT), MOD (LFO RATE, DEPTH, DEST), ENV (ATTACK, DECAY, RELEASE), HALL (AMOUNT, TIME, TONE), ECHO (AMOUNT, TIME as a note value, FEEDBACK), GLO (VOICES, VELOCITY, METRONOME, the identity; tabs GLO, MIDI, USB, SCREEN, DEBUG) and ARP (the arp's ladder, MODE, RATE, OCTAVES)"></p>

<p align="center"><img src="terykons/docs/img/readme-icons.png" width="560" alt="The engines' poster: each engine's neon icon in its own colour, with its name"></p>

| Button | Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- | --- |
| HOME | HOME (the terricons) | TEMPO (30 to 300 BPM) | SWING (50 to 75 %) | LENGTH (1 to 64 steps) | — |
| HOME again | TEMPO (its knobs shown; any key taps the tempo) | TEMPO | SWING | LENGTH | SPEED |
| HOME again | PATTERN: this pattern's own, or the song's (OWN, SONG) | SOUND | MIXER | EFFECT | TEMPO |
| HOME again | SONG: the patterns in order, each row its repeats and mutes; PLAY there plays it, REC records it; HOME again: back | PATTERN | REPEAT | AT END (LOOP, STOP) | MOVE |
| EDIT | OSC, then the sound's other pages, FILTER, FLT MOD and OUTPUT (EDIT again; held with SELECT: a jump) | TIMBRE | MORPH | HARMONICS | LEVEL |
| EDIT on | FILTER (a synth track's, 0.52) | CUTOFF (20 Hz to 19.9 kHz) | RESONANCE | TYPE (LP, BP, HP) | ENV AMT |
| EDIT on | FLT MOD | ENV AMT (-50 to +50: the envelope on the cutoff) | KEY TRACK (0 to 100 %) | VEL | CUTOFF |
| LFO | MOD (the synth track's) | LFO RATE (0.05 to 20 Hz) | LFO DEPTH | LFO DEST (TIMBRE, MORPH, PITCH, CUTOFF) | CUTOFF |
| ENV | ENV (the synth track's) | ATTACK (0 to 2 s) | DECAY (0 to 2 s, to 70 %) | RELEASE (0 to 4 s) | SUSTAIN |
| GLO | GLO | VOICES, the track's (OFF, MONO, 2, 3, 4; four in all) | VELOCITY (ON, OFF) | METRONOME (OFF, REC, COUNT) | — |
| GLO again | MIDI | CHANNEL: the track's (OFF, 1 to 16) | IN (SELECTED, CHANNELS) | CLOCK (OFF, IN, OUT, IN+OUT) | — |
| GLO again | USB | The computer's inputs: the mix on 1-2, each track on its own, 3 to 10 (no knob) | — | — | — |
| GLO again | SCREEN | THEME: the screen's colours (AMBER MONO as it comes, TEAL, AMBER, CYAN, ICE, GREEN, LIME, VIOLET, PINK, RED, MONO) | SKY: the sky of HOME, FX and the show (DAY, NIGHT) | SHOW: the show after so long playing untouched (OFF, 10 S, 30 S, 1 MIN, 2 MIN) | — |
| FX | HALL | AMOUNT (into the reverb) | TIME (the tail) | TONE (dark to bright) | DIFFUSE |
| FX again | TAPE | QUALITY (DIGITAL, VINTAGE, CLEAN TAPE, DIRTY TAPE) | DIFFUSE | MOD (the tail's movement) | HALL |
| FX again | ECHO | AMOUNT (into the echo) | TIME (1/32 to 1/2, triplets and dotted, at the tempo) | FEEDBACK | HALL |
| FX again | MASTER | DRIVE | WARMTH | MIX | HALL |
| FX again | GLUE | GLUE (how hard the compressor holds) | ATTACK (0.1 to 30 ms) | RELEASE (0.1 to 1.2 s, AUTO) | MIX |
| FX again | EQ | LOW (120 Hz) | MID | HIGH (7 kHz), each ±12 dB | MID FREQ (200 Hz to 5 kHz) |
| ARP | ARP | MODE (OFF, UP, DOWN, UP-DOWN, RANDOM, AS PLAYED, CHORD) | RATE (1/32 to 1/2, at the tempo) | OCTAVES (1 to 4) | GATE |
| ARP again | ARP 2 | GATE (5 to 100 %) | HOLD (OFF, ON) | — | RATE |
| ARP again | RANDOM (a drum track's ARP at once) | NOTES (a drum's HITS) | VELOCITY | SOUND (TIMBRE, MORPH, CUTOFF as locks) | ROLL (another throw) |
| GLO again | DEBUG | one/two cores | reset peaks/counters | MHZ: the CPU from the next start (360, 396; SAVE) | — |
| SEL | MIXER | VOL (the selected track's fader) | SEND (its share through the effect) | RETURN (HALL's AMOUNT); white keys 1–8 mute the tracks, black keys 1–8 solo them | PAN |
| SEL again | PAN | PAN: the selected track's place (L50 to C to R50) | — | —; the keys mute and solo, as on the mixer | — |
| SEL again | FILTER (0.52) | FILTER: the selected track's (centre OFF; left LP, its cutoff down; right HP, up) | RESONANCE | —; the keys mute and solo, as on the mixer | — |
| SEL | SIDECHAIN | SOURCE | DEPTH | THRESH | RELEASE |
| SEL | SC TIME | ATTACK | RELEASE | RATIO | DEPTH |
| SEQ | SEQ | TEMPO | SWING | LENGTH | SPEED |
| SEQ, a step held, then EDIT | the step's own | MICRO (-50 to +50 % of a 16th) | RATCHET (OFF, X2, X3, X4, X6, X8) | COND | SLIDE |
| EDIT | 6-OP FM • OP | LEVEL | COARSE | FINE | OP 1–6 |

**6-OP FM** opens in QUICK (6 pages). Hold EDIT and turn K4 right for DEEP (15 pages) or left for QUICK.

SELECT picks the track (S1–S4, D1–D4) the keys, ALGO, PRESET, OSC, VOICES and the steps are for; ALGO picks its
engine (on a drum track: bass drum, snare, hi-hat), OCT- and OCT+ the octave (-2 to +2), MASTER the volume, SAVE
stores the settings and pattern, EDIT opens the sound's pages. Sound pages include the engine's extra controls and OUTPUT (tune, level, AUX mix);
PRESET browses the factory banks and the user presets for this engine; with a step held, the step's own sound.
Hold SAVE for the 64 user slots (four pages, OCT-/+); SELECT picks the sound's name, a place of Donetsk oblast; a white key saves or replaces that slot once they show (let go with nothing chosen, the settings are saved). A queued preset
is written after stopping and releasing the notes; wait for PRESET SAVED before powering off. SEQ turns step mode on (the white keys are the steps; hold one and turn K1..K3 for its note,
velocity, duration; on another page, EDIT's, LFO, ENV or the mixer's, step mode stays on and a step held locks the
knob turned, SEQ blinking there and four squares in the header, SEQ back to the grid; the black keys 1–8 the tracks; OCT- / OCT+ the pages; SEQ held and a step: the length; SEQ again:
the selected track alone, a synth track's notes as a piano roll, a drum's 64 steps; a third time: out; held 0.4 s,
SEQ and EDIT show what they do held), PLAY
starts and stops, REC (stopped) records notes and chords step by step. HOME held with a white key or with K4, picks the
pattern (playing: at the pattern's end). The tabs under the header show the open button's pages, the one you are on filled; its button is lit; held, SELECT jumps through them. PLAY flashes green on the beat. SEL opens
the mixer from every page, again PAN (each track's place from left to right), again FILTER (each track's filter), again back. The effect takes nothing in with both AMOUNTs at 0; once its tails have died away it is
off, and costs nothing then.

DEBUG keeps two-core mode on by default. Its controls are temporary and are not saved. Heavy FX settings can
still trigger voice cuts above 90% of an audio block; the smoothed CPU meter can hide short peaks. See
[the measured results](terykons/docs/DUAL_CORE_RESULTS.md) and [the debug guide](terykons/docs/DUAL_CORE_DEBUG.md).

## The engines

K1 TIMBRE, K2 MORPH, K3 HARMONICS (shown with engine-specific names); in ALGO's order (Plaits' own):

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
| 14 | BASS DRUM | Brightness | Decay | Attack, overdrive |
| 15 | SNARE | Drum modes | Decay | Tone against noise |
| 16 | HI-HAT | High-pass | Decay | Metal against noise |
| 17 | VA VCF | Cutoff | Waveform, sub | Resonance |
| 18 | PHASE DIST | Amount | Asymmetry | Frequency |
| 19 | 6-OP FM 1 | Brightness | Envelope stretch | Patch: basses, synths |
| 20 | 6-OP FM 2 | Brightness | Envelope stretch | Patch: keys, plucks, percussion |
| 21 | 6-OP FM 3 | Brightness | Envelope stretch | Patch: organs, pads, strings, brass |
| 22 | TERRAIN | Path radius | Path offset | Terrain |
| 23 | STRING MCH | Chorus, filter | Waveform | Chord |
| 24 | CHIPTUNE | Arpeggio | Pulse width, sync | Chord |

A note plays an engine as Plaits' trigger would: most engines sound while the note is held; STRING and MODAL are
struck, then keep sounding; the drums, the 6-OP FM banks, SPEECH's words and PARTICLE take each note as a gate. The
manual has the details: [terykons/docs/MANUAL.md](terykons/docs/MANUAL.md).

## Install

In Chrome or Edge, open [https://gravkode.github.io/gravkode-fm1/install/](https://gravkode.github.io/gravkode-fm1/install/), connect the FM-1 by USB (a data cable)
and press Install. The site also has the manual and Terykons in the browser, played with the mouse or the keyboard.

From a build of your own: `python3 base/tools/make_site.py terykons terykons/build/terykons-0.52.0.fwsc 0.52.0
terykons/build/site`, then `python3 -m http.server 8080 --directory terykons/build/site` and
`http://localhost:8080/install/`.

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
python3 base/tools/build.py terykons --release 0.52.0   # terykons/build/terykons-0.52.0.fwsc
python3 base/tools/build.py terykons --host             # the simulator, for the tests:
terykons/build/host/terykons_host terykons/tests/basic.txt terykons/build/host
python3 base/tools/build.py terykons --web              # the browser emulator (Emscripten)
```

The tests (`terykons/tests/`): `basic.txt` (keys, octave, saving, MIDI), `engines.txt` (every engine plays),
`voices.txt` (polyphony, MONO, velocity), `fx.txt` (the effect: HALL, TAPE, ECHO, its lake, saving, older settings), `arp.txt` (the arpeggiator), `locks.txt` (parameter locks), `envlfo.txt` (each synth track's ENV and LFO), `tap.txt` (tap tempo), `midi.txt` (GLO's MIDI page: channels, IN, CLOCK), `usb.txt` (USB audio: the mix and each track on its input), `copy.txt` (patterns copied, pasted, cleared), `chain.txt` (chains),
`dual_core.txt` (DEBUG and worker scheduling), `seq.txt` (the sequencer), `rec.txt` (live recording, the metronome), `theme.txt` (the screen's colours), `mixer.txt` (the mixer), `pan.txt` (PAN: each side, saving, older settings), `filter.txt` (a synth track's filter: its pages, the envelope, key tracking, the LFO, a CUTOFF lock, a preset, older settings), `mix_filter.txt` (the mixer's FILTER: LP, HP, the centre, RESONANCE, a drum's, saving, older settings), `show.txt` (the show: when it starts and ends, SHOW, older settings), `browser.txt` (HOME's terricons, the presets' browser), `playback.txt` (all eight tracks playing, VOICES shared out), `tracks.txt` (the synth tracks), `drums.txt` (the drum tracks), `patterns.txt` (the patterns), `icons.txt` (the icons), `presets.txt` (browsing, saving, reboot and deferred/error writes), `names.txt` (the sounds' names, SAVE with SELECT, DURATION, SEL back, SEQ while recording), `safety.txt` (ALGO back, SAVE's slots first, paste and clear asked, undo, LOCK's padlock), `nav.txt` (the tabs, a page button held with SELECT, the buttons' lights, LOCK's blink), `soundlock.txt` (a step's own sound: chosen, heard, played, put back, taken off, saved, the next pattern's, its knobs), `sound_pages.txt` (advanced controls, all six FM operators, animation and migration), `seq_test.c` (its timing, to the sample, and
`bank_test.c`, the patterns' flash: `run_seq_test.py`), `migrate/` (what 0.45 to 0.77 saved, read by today's:
`run_migrate_test.py`), `screens.txt` (the screenshots). More in
[terykons/README.md](terykons/README.md).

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
