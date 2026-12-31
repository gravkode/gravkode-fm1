# Terykons

Terykons turns the M-VAVE FM-1 into a polyphonic synthesizer on the sound engines of Mutable Instruments'
Plaits, 21 for the synth tracks and six for the drums, through an echo in time with the tempo and the reverb of Mutable Instruments' Beads: up to four voices, each its
own engine, played from the keys with velocity or over MIDI, shaped by an envelope and moved by an LFO, and a
sequencer of eight tracks of 64 steps, four synth tracks (each its own engine) and four drum tracks (Plaits' bass
drums, snares and hi-hats, each with four pages of knobs), in sixteen patterns, with swing and MIDI clock. Everything is on the
FM-1's own panel and screen; the settings and the pattern stay across a power cycle. Until 0.36 it was called GRAV CODE.

![Terykons playing a chord on CHORDS: its sound page, its icon alive, INVERSION, WAVE and CHORD as knobs, CHORD just turned (grown, lit)](img/screen-playing.png "A chord on CHORDS")

---

## Contents

[Quick start](#quick-start) · [Common tasks](#common-tasks) · [LIVE](#live)

1. Install
2. The screen
3. Controls
4. The pages
5. The sequencer
6. The engines
7. The effect (FX)
8. Voices and velocity
9. Saving
10. MIDI and USB audio
11. CPU and its limits
12. Troubleshooting
13. Credits and licences

---

## Quick start

![The FM-1's panel in Terykons: MASTER the volume, SELECT the track, PRESET the sounds, ALGO the engine; K1 to K4 the page's four knobs, HOME + K4 the pattern; OCT- and OCT+ the octave (in step mode the pages of steps); the buttons FX the effect, SEL the mixer, ENV the envelope, LFO the modulation, EDIT the sound, GLO the settings, HOME the main page, SAVE (held: the presets), ARP the arpeggio, SEQ the steps, PLAY start and stop, REC recording; the white keys numbered 1 to 16, the steps in step mode; the first eight black keys S1 to S4 and D1 to D4, the tracks in step mode](img/panel.png "The panel")

1. **Install** Terykons from the site's installer page in Chrome or Edge, over USB (section 1). It starts on HOME:
   the mine by night. A new FM-1 comes with six demos in patterns 1 to 6: PLAY plays the first, TECHNO; hold HOME
   and press white key 2 to 6 for AMBIENT, ELECTRO, HARD TECHNO, ACID TECHNO and DUB TECHNO (an FM-1 that ran
   Terykons before keeps its own: GLO's DEMOS page puts them into its empty patterns, section 4). A track's terricon
   rises once it has steps.
2. **Play.** The keys play the selected track, S1 as it starts. SELECT picks the track: S1 to S4 are synths, D1 to
   D4 drums. ALGO picks the track's engine; PRESET goes through its sounds, every engine's, each heard as you turn.
   On HOME OCT- and OCT+ change the octave; on a page with tabs they turn the pages.
3. **Shape the sound.** EDIT opens the sound's pages (OSC first; EDIT again for the next). K1–K4 follow the labels on screen. ENV is the envelope, LFO the modulation, FX the effect (HALL, TAPE,
   ECHO) and the whole mix (MASTER, GLUE, EQ), SEL the mixer.
4. **Make a beat.** SEQ turns on step mode: every track's 16 steps on the screen, and the white keys are the
   selected track's steps. Tap a key to put its step on or off; the first eight black keys pick the track. PLAY
   starts and stops. Hold a step and turn K1, K2, K3 for its note, its velocity, how long it lasts.
5. **Record live.** While it plays, REC records what you play into the selected track, each note on the nearest step.
   REC again stops recording; the song plays on.
6. **Lock a knob on a step.** In step mode open the knob's page (EDIT, LFO or ENV). Hold a step and turn the
   knob: that step plays with its own value.
7. **Patterns.** Hold HOME and press a white key: one of sixteen patterns (HOME + K4 steps through them too).
8. **Save.** Stopped, the settings keep themselves a moment later. Tap SAVE to keep the pattern you are on as well;
   SAVE stays lit while something is unsaved. Hold SAVE to keep the sound as one of your presets.
9. **Lost?** HOME goes home. Hold SEQ, EDIT, HOME or SAVE for a moment: the screen shows what its keys do.

## Common tasks

- **Get the demos back:** GLO until DEMOS, turn K1: those missing go into the empty patterns, none overwritten; K2
  picks a whole song instead, K3 puts new demos for old ones left as they came (section 4).
- **Pick a sound for a track:** SELECT the track, turn PRESET. The list opens on the kind of the sound you have; OCT-
  and OCT+ go to another kind (BASS, LEAD, PAD ...), HOME held and SEQ puts the sound you had back. For another engine, turn ALGO.
- **Write a melody step by step:** stop, then REC. Play notes or chords: each fills the next step. SELECT skips a
  step. REC again to finish (section 5).
- **Set a track's length:** hold SEQ and press the white key of its last step (in step mode, OCT+ first for steps 17
  to 64), or turn K3 LENGTH on HOME, TEMPO or the grid: a step at a time up to 16, then 32 and 64 at once.
- **Make the mix sit together:** FX until GLUE, K1 until the needle moves 2 to 4 DB on the loud hits (section 4).
- **Swing:** K2 on HOME, TEMPO or the grid swings the selected track; with SEQ held, every track.
- **Tap the tempo:** HOME, then HOME again: TEMPO. Tap any key on the beat.
- **Chain patterns:** hold HOME and press several white keys one after another; they play in turn (section 5).
- **Arrange a song:** HOME four times: SONG. White keys add the patterns in order, PLAY plays them (section 4, SONG).
- **Copy a pattern into another:** hold HOME and press OCT- (copy); pick the other pattern (HOME and its key); hold
  HOME and press OCT+ twice (paste).
- **Start a track over:** hold SEQ and press REC: its steps and automation are gone. Keep REC down for a second: its
  sound too (section 5).
- **Start a pattern over:** hold HOME and press REC; keep REC down for a second to reset the eight sounds and the mixer
  as well.
- **Undo a clear or a paste:** hold HOME and press SEQ.
- **Build a beat in a few turns:** on a drum track press ARP twice: EUCLID. K1 sets how many hits, K2 over how many
  steps, K3 moves them later (section 4).
- **Play in a key, a chord a key:** on a synth track press ARP, then OCT-: KEYS. K1 and K2 pick the scale the white keys
  play, K3 the chord under each (section 4).
- **Give a step its own sound:** in step mode hold the step and turn PRESET (section 5, Parameter locks).
- **Mute and solo:** hold FX; the white keys 1 to 8 mute the tracks, the black keys solo them. FX + OCT- takes all the
  drums out, FX + OCT+ brings everything back. The mixer (SEL) has the same keys.
- **Cut the beat, loop it, stop it like a tape:** hold FX and one of the white keys 9 to 16 ([LIVE](#live)).
- **Save your sound:** hold SAVE; turn SELECT for its name; press a white key for its slot, twice if the slots were
  not shown yet (section 9).
- **Record every track into a computer:** over USB the FM-1 is a sound card of ten inputs: the mix and each track on
  its own (section 10).
- **Back up everything:** the site's companion page, over USB (section 9).
- **Play in time with Ableton Live or a phone:** GLO until LINK, K1 to the right (section 4, LINK).
- **Follow a MIDI clock:** GLO to its MIDI page, K3 CLOCK to IN (section 4).
- **Play it from a computer or a phone without a cable:** GLO until BT, K1 to the right; then pick Terykons and its
  four characters (Terykons 1A9F, say) among the computer's or the phone's Bluetooth MIDI devices (section 10).
- **Listen in Bluetooth headphones:** GLO until BT AUDIO, K1 to the right, pick them with K2, K3 to the right (section 4).

---

## LIVE

![LIVE, held open with FX: the two bars' strip, the eight tracks, CUT 3 held and lit, then the drums out and in](img/live.gif "LIVE")

Hold **FX**. LIVE opens over any page, playing or stopped; let FX go, and the page is back. A key, a knob or OCT pressed
at once works without waiting for the picture. A short tap of FX opens its own pages as ever (HALL first), and FX held with
SELECT still walks them. To keep LIVE open with both hands free: FX held, then HOME; HOME held, then FX; or HOME + SEL.
HOME leaves it.

![S2 and D1 are out, the rest plays](img/screen-live.png)

- **White keys 1 to 8** mute S1 to S4 and D1 to D4, again: on. **Black keys 1 to 8** solo them. These are the mixer's
  mutes and solos: they stay when LIVE closes and when the pattern changes, and the mutes are saved with the settings.
- **OCT-** takes the four drums out (DRUMS OUT). **OCT+** brings every track back, lifts the solos and puts the four knobs
  at rest (ALL IN).
- **White keys 9 to 16** change the finished mix for as long as a key is held; the song goes on underneath. Of several held,
  the one pressed last is heard. FX may be let go meanwhile: the effect lasts until its key is up.

| White key | Effect | What it does |
| --- | --- | --- |
| 9 to 12 | CUT 1 to CUT 4 | The beat in sixteenths, some repeated, some backwards, some an octave up or down: four patterns, two bars long, from the last beat alone to every sixteenth |
| 13, 14 | LOOP 1/8, LOOP 1/16 | The eighth or the sixteenth from the moment of the press, round and round |
| 15 | REVERSE (REV on the page) | Every sixteenth back to front |
| 16 | TAPE STOP | The tape slows and stands still in two beats |

| Knob | At rest | What it does |
| --- | --- | --- |
| K1 CUT | 50 | How finely the effects cut: twice as fine from 63, four times from 88, twice as coarse under 25 |
| K2 FILTER | 0 | A filter on the whole mix, the last in the chain: low-pass to the left (-20: 1.8 kHz, -30: 590 Hz), high-pass to the right (+10: 65 Hz, +20: 220 Hz) |
| K3 SPACE | 0 | More HALL and ECHO at once, for the tracks with some SEND |
| K4 HEAT | 0 | More DRIVE and WARMTH, through MASTER's MIX |

![LOOP 1/8 held: its name over the scene, its key lit, the strip in eighths](img/screen-live-loop.png)

The knobs add to what the pages say and go on after LIVE is closed; the header then says LIVE over the engine's name. They
are not saved: at power-on they are at rest. The effects use ECHO's memory, so while one is held the echo is silent. They
are heard on the output and on USB 1-2; USB 3-10 have the tracks as they are. Nothing done here is recorded into the pattern.

**Try a break.** Let a demo play and hold FX. In the last beat of a bar hold white 9. On the next bar press OCT- and turn K2 left
to -30. Four bars later hold white 14 for the last beat, let it go and press OCT+ on the one.

**From an older version.** Scenes A and B, MORPH, MAP, the groups of mutes and the ready sets are gone. What was saved of
them stays unread in the settings; the patterns, the sounds and the songs play as they did.


---

## 1. Install

**Try it first:** the emulator on the site runs the same code in the browser, with sound, played with the mouse, a
touch screen or the computer keyboard.

**Install from the browser:** in Chrome or Edge, connect the FM-1 by USB (a data cable), open the installer
(https://gravkode.github.io/gravkode-fm1/install/) and press Install. The browser asks once to allow MIDI: allow it.
Don't unplug the cable while it writes; the FM-1 restarts into Terykons when it is done. Coming from another firmware,
leave it running as it is: no update mode is needed.

**Install from a terminal:** `python3 base/tools/fm1_install.py terykons-VERSION.fwsc`, from a copy of the repository (it
needs Python's `mido` and `python-rtmidi`).

**Back to the stock firmware:** the installer's last section writes M-VAVE's own firmware back. Installing is at
your own risk.

**Other firmwares:** Terykons does not read other firmwares' projects, sounds or samples. It keeps its own in the
FM-1's flash, where it can write over what another firmware saved there: keep that with the other firmware's own
tools first. Before you install another firmware, the companion page keeps Terykons' patterns, sounds and settings as
files (section 9).

**Newer FM-1s** (sold since autumn 2026, the FM-1 / M-VAVE logo under the screen, a UC25HQ80 flash chip) need
Terykons 0.44.1 or later. With an older version on them, SAVE keeps nothing past a power-off, the patterns cannot be
written, an update cannot start from Terykons (the way out: section 12, The installer can't reach it at all), and the
screen's colours are washed out, without reds, or the screen stays blank. The first FM-1s are not affected.
Terykons knows the newer chip and screen from fm1-base, but it has been tried on a first FM-1 only: on a newer one,
back up with the companion page first, and if something is off, write to the address at the foot of the site.

---

## 2. The screen

![Terykons' splash at power-on: five terricons in ink on paper; TERYKONS, SYNTHESIZER FOR THE M-VAVE FM-1, the version and DEVELOPED BY GRAVCODE under them](img/screen-logo.png "The splash")

At power-on, the logo: five terricons in ink, the name, the version and DEVELOPED BY GRAVCODE under them, for about
four seconds while the FM-1 starts (a key, a button or a knob turned ends it at once; the FM-1 plays meanwhile).

![The OSC page at rest: the engine (WAVESHAPE) and the tempo (120 BPM) at the top, the battery at the right; the tabs OSC, SHAPE, FILTER, FLT MOD and an arrow to the rest, OSC filled, 1/8 at the right; S1 and WAVESHAPE under them, its icon, alive, at the right; FOLD 65, ASYMMETRY 50, CURVE 75, LEVEL 100 as knobs; the page's state, OCT +0, PRESET INIT, VOL 50%, CPU 0%](img/screen-osc.png "The OSC page")

From the top:

- **The header:** the selected track, large, on every page (S2: filled; only framed while the track is muted, or silent
  for another's solo), a synth's in a square, a drum's in a disc; beside it SYNTH or DRUM (LIVE while a LIVE knob is off its rest) over its engine, as SELECT and ALGO change it; in the middle the tempo, the whole song's,
  in BPM (in the theme's colour while a MIDI clock coming in leads, section 5); the pattern playing (P01), a small
  square by its number while it has something of its own (PATTERN, section 4), and a triangle while it plays, a square stopped, a red dot recording; four squares, one of them grey, while step mode is
  on, on every page; the battery: three bars, green when full, yellow, then red; a lightning bolt while the FM-1 runs
  on USB power. Terykons starts on HOME, the terricons (section 5).
- **The tabs:** the pages of the open page's button, side by side, the one you are on filled in the theme's colour:
  EDIT's are the selected track's sound pages (OSC, the engine's own, a synth track's FILTER, FLT MOD, CHARACTER, SUB and UNISON, OUTPUT),
  GLO's GLO, MIDI, USB, BT, BT AUDIO, LINK, SCREEN, DEMOS and DEBUG, FX's HALL, TAPE, ECHO, MASTER, GLUE and EQ, ARP's ARP, ARP 2, RANDOM, EUCLID and KEYS, SEL's MIXER, PAN,
  FILTER, SIDECHAIN and SC TIME, HOME's HOME, TEMPO, PATTERN and SONG (HOME's terricons have none: the whole screen is theirs), ENV's ENV and ENV 2;
  LFO's one; LIVE has none. When the names do not fit in equal widths, each tab is as wide as its name. A 6-OP FM
  bank's 18 DEEP pages do not fit: a window of them round the one you are on, < and > at its ends, its place of how
  many at the right (10/18).
- **The track selected** (S1 to S4, D1 to D4) and its engine, by its name, small, under the tabs (on the effect's
  pages over the sky; GLO's, the mixer's and PAN show every track themselves). Turning SELECT shows the track's
  card for a moment, over the whole page: the synths in a row of squares, the drums in a row of discs, the selected one filled, a mark under those with
  steps; its name large, its engine and the engine's icon, its preset, its voices, its steps (section 5).
- **The page’s parameters** as knobs, K1 to K4, on every page: a thin ring, ticks over its travel lit up to
  the value, a pointer easing to it; the name above, the value under. A knob that starts from the middle (TUNE,
  ENV AMT, PAN) has a longer tick there. The knob being turned grows a little and takes the theme's colour, then
  settles back. In step mode (SEQ) its knobs are small, at the page's top, above the tracks' steps (section 5); on
  the mixer's pages (MIXER, PAN, FILTER, SIDECHAIN, SC TIME), the effect's and the arp's small too, in the bottom band.
- **The bottom band:** the page's state (a sound page: EDIT NEXT TAB, EDIT + SELECT JUMP; a 6-OP FM bank's: EDIT + K4 DEEP or
  QUICK); OCT (the octave), PRESET (the selected sound, a * after it once edited; CUSTOM when it is no preset), VOL (MASTER); a message, or the last MIDI message in and where from
  (USB, BLE for Bluetooth, or TRS). CPU shows average audio load. From 90% the display shows the peak (PK, yellow).
  SH (orange) means a voice was dropped to stay on time. XR (red) means an audio block ran late.
  Turn K2 on DEBUG to clear the counters and peak. In step mode one line: PLAY or STOP, REC or STEP (the track alone: its name and
  NOTES, a drum's STEPS), the pattern, UNSAVED, and CPU (the engine is in the header). In step mode on another page,
  the page's state is the 16 steps on the white keys and STEP. On the mixer's pages, the effect's and the arp's:
  the page's knobs, small, and under them what the mixer's keys do, ECHO's time and whether the effect is on, or the
  notes the arp holds; and CPU. The keys are not drawn: the FM-1's own are under the screen.

---

## 3. Controls

![The FM-1's panel with what each control does in Terykons: the knobs MASTER (volume), SELECT (track), PRESET (sounds), ALGO (engine), K1 to K4 (the page's knobs), HOME + K4 (pattern); OCT- and OCT+; the buttons FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC; the white keys 1 to 16, the steps; the black keys S1 to D4, the tracks](img/panel.png "The panel")

| Control | What it does |
| --- | --- |
| Keys | Play, with velocity (or a fixed one: GLO). 27 keys, F3 to G5 at OCT +0. On the TEMPO page: tap the tempo. On the mixer's pages: mute and solo. On SONG: the rows' patterns and mutes. On LIVE: mutes, solos and effects |
| OCT- / OCT+ | On HOME and LFO the octave, -2 to +2; keys held keep their notes until they are let go. On a page with others beside it (EDIT's, ENV, ARP, FX, GLO, SEL's, TEMPO, PATTERN): the page before, the next, round, as its button tapped again; from PATTERN to SONG only HOME goes. On LIVE, or with FX held: the drums out (OCT-), everything back in (OCT+). In the presets' browser: another kind of sounds. Hold EDIT for the octave on any page. In step mode: the pages of steps (on SEL's pages, whose keys mute, still SEL's); with a step held, copy it (OCT-) and paste it on the steps held (OCT+). On SONG: a row deleted (OCT-), copied (OCT+); the octave stays |
| ALGO (knob) | The selected track's engine: a synth track's 21 in Plaits' order, round from the last to the first; a drum track's: its drum, one of six (section 6). Each turn shows the engine's splash for a moment. An engine left with its extra controls turned or a preset on comes back as it was left (section 6). With a step held in step mode: that step's condition, COND (section 5) |
| PRESET (knob) | The presets' browser (section 9): the sounds the track can play, by kind; each chosen plays at once, the engine changing with it. OCT- and OCT+ (or EDIT held and PRESET turned) another kind, HOME held and SEQ back as it was; it closes 3 s after the last turn. A sound changed after its preset reads its name with a *. With a step held in step mode: that step's own sound (section 5) |
| SELECT (knob) | The track: S1 to S4, then D1 to D4, on every page but SONG, where it moves the cursor (the keys, MIDI in, PRESET, OSC, VOICES and the steps are for it); while step recording, the step |
| K1, K2, K3 | The page's first three parameters (the GLO page: its settings) |
| K4 | The page's fourth parameter (on GLO's pages past the first: the next page). HOME + K4 changes patterns. Hold a step first, then EDIT: K1 to K4 are the step's MICRO, RATCHET, COND and SLIDE (section 5) |
| HOME | Home: from every page HOME's terricons (every track); on them, TEMPO (TEMPO, SWING, LENGTH); again PATTERN (what this pattern has of its own); again SONG (the patterns in order); again the terricons. From step mode, on any page: the terricons, step mode off. Hold HOME and a white key: choose a pattern (several one after another: a chain); with OCT-, OCT+, REC: copy, paste (pressed twice), clear it (REC tapped; UNDO brings it back); with EDIT: reload it, as last saved (pressed twice); with SEQ: undo (section 5); with SEL or FX: LIVE, open until HOME |
| LFO | The MOD page: the selected synth track's LFO RATE, LFO DEPTH, LFO DEST |
| ENV | The ENV page: the selected synth track's ATTACK, DECAY, RELEASE; again ENV 2: its SUSTAIN, CURVE, RANGE |
| GLO | The GLO page: VOICES, VELOCITY, METRONOME, QUANTIZE; again MIDI (the tracks' channels, IN, CLOCK); again USB (the computer's inputs, the mix and each track on its own); again BT (Bluetooth MIDI, on or off); again BT AUDIO (the mix to Bluetooth headphones); again LINK (Ableton Link: one tempo and beat with Live and other apps); again SCREEN (THEME, the screen's colours; SKY); again DEMOS (the demos, or a factory song, into the empty patterns); again DEBUG (section 11). From another page it opens the one shown last. Hold GLO and turn SELECT to jump to any of them |
| FX | Tapped, the effect's pages, again for the next: HALL, TAPE, ECHO, MASTER (section 7), GLUE, EQ (section 4). Held: [LIVE](#live), until it is let go; with HOME, LIVE stays open; with SELECT, a jump among the effect's pages. Half lit while the effect runs |
| ARP | The selected synth track's arpeggiator: ARP (MODE, RATE, OCTAVES), again ARP 2 (GATE, HOLD), again RANDOM: the track's steps varied by chance, again EUCLID: hits spread evenly over them, again KEYS: a scale and a chord for the keys (section 4); on a drum track RANDOM at once, again EUCLID. Held with SELECT, a jump. Half lit while the arp is on |
| EDIT | The sound: the selected track's sound pages, OSC → extra sound pages → FILTER → FLT MOD → CHARACTER → SUB → UNISON → OUTPUT and round, opening on the one last shown; a drum track's DRUM → SHAPE → CLICK → OUTPUT. Hold EDIT and turn SELECT to jump through them (a 6-OP FM bank has 9 or 18). Held with a white key: that step's locks cleared (section 5). In step mode the white keys stay the steps on these pages: a step held and a knob turned locks it. Held alone for 0.4 s: its hint (below); let go then, nothing |
| SEL | The MIXER (section 4), from every page; SEL again: PAN (each track's place from left to right); again: FILTER (each track's filter, LP or HP), then SIDECHAIN and SC TIME, then back to the page it was opened on (step mode as it was; from a sound page, the selected track's own, even if another track was chosen meanwhile). The keys mute and solo there in step mode too; a step held as SEL goes down: the mixer's knobs lock on it (section 5). Held while the song plays: a FILL, until it is let go, and no page changes (section 5). With HOME: LIVE |
| SEQ | Step mode: every track on the screen, the white keys their steps (section 5). Lit while on. SEQ again: the selected track alone, a synth track's notes as a piano roll, a drum track's 64 steps; a third time: back to the page it was pressed on. Step mode stays on other pages: SEQ blinks there, and SEQ goes back to the grid. Held and a white key: the LENGTH, on every page; held and OCT- / OCT+: the track copied, pasted (pressed twice); held and K3 where LENGTH is: the track doubled or halved; held and a knob turned on a page that locks: an ALL lock, on every step; held and PRESET: the track's sound for the whole pattern; held and EDIT: its ALL locks cleared (section 5); held 0.4 s, its hint (below) |
| PLAY | The sequencer: start, stop; on SONG, the song from the row chosen (section 4). Green on each beat while it plays; red while recording |
| REC | Stopped: step recording; playing: live recording (section 5); on SONG, a song recorded as you play (section 4). Held while recording and a knob turned: a lock on the step playing; recording goes on. SEQ held, then REC: the selected track's steps and automation cleared; REC kept down for a second: its sound too. HOME held, then REC: the same for the whole pattern. HOME + SEQ undoes either (section 5) |
| MASTER | The volume, glided: no step in the sound |
| SAVE | Tap: stores settings and pattern, the white keys lighting one after another, first to last (stopped, the settings also keep themselves, section 9). Hold: user preset slots; SELECT the sound's name, a place of Donetsk oblast; OCT-/+ changes page; once the slots show, a white key saves or replaces a slot (a key pressed before that only shows them); let go with nothing chosen, the settings as a tap. Lit while changes remain unsaved (section 9) |

**The pages' buttons.** The button of the page shown is lit, steady; the tabs say which of its pages it is. Every page
button works alike: from another page it opens its own (EDIT, GLO, FX, ARP and ENV: the one shown last); on its pages a tap
opens the next, round; EDIT, GLO, FX or ARP held, SELECT jumps through them either way, and letting go stays there. SEL, GLO or
ARP held while another button is pressed: only that button acts, and letting go opens no page. Blinking means
something is going on: SEQ while step mode is on another page, REC while recording. FX and ARP are half lit while the
effect or the selected track's arp is on, so the open page's button is never mistaken for them. A screen reader hears
the page and its place: PAGE MIDI, 2 OF 9.

![SEQ held on TEMPO: its hint over the page's foot, SEQ HELD, LET GO STEP MODE; KEY LENGTH, REC CLEAR S1, HOLD: SOUND, OCT-/+ COPY, PASTE TRACK, K2 SWING, ALL TRACKS, K3 LENGTH X2, /2](img/screen-hint-seq.png "SEQ held")
![EDIT held on CHORDS' FILTER page: EDIT HELD; KEY CLEAR ITS LOCKS, SELECT THE SOUND'S PAGES, OCT-/+ OCTAVE, LOCKS SEQ, HOLD A STEP](img/screen-hint-edit.png "EDIT held")

**The buttons held.** SEQ or EDIT held for 0.4 s with nothing else pressed shows what it does held, in a frame over
the page's foot (and says it to a screen reader), until it is used or let go; a tap shows nothing. SEQ: a white key
the LENGTH, REC the track cleared (kept down, its sound too), OCT-/+ the track copied and pasted, K2 every track's swing and K3 the track doubled
or halved (where TEMPO, SWING and LENGTH are: HOME, the grid, TEMPO), and what letting go does (STEP MODE, THE TRACK, STEP MODE OFF, THE GRID); none while recording live, where SEQ held
erases. EDIT: a white key its step's locks cleared, SELECT the sound's pages, OCT-/+ the octave (in step mode the page of steps), and where the locks are (SEQ, HOLD A
STEP; in step mode HOLD A STEP, TURN, and STEP HELD FIRST: MICRO, RATCHET; on a 6-OP FM bank K4 QUICK / DEEP in their place). With a step held first, EDIT
shows the step's own four on the knobs instead. HOME held shows the patterns with its own (OCT- COPY, OCT+ PASTE, REC CLEAR,
EDIT RELOAD, SEQ UNDO), SAVE held the slots with its (SELECT NAME, OCT-/+ PAGE, KEY SAVE).

**At power-on:** OCT- and OCT+ held is the panel's setup (the knobs' and keys' calibration); REC held starts the
chip's own update mode, the last way in when Terykons starts but its USB can't be reached. The browser's installer does
not see an FM-1 there, a rescue script does (section 12).

---

## 4. The pages

### HOME

HOME's terricons, Terykons' main page, the song at a glance: section 5. In step mode the page is called SEQ.

### TEMPO (HOME again)

![The TEMPO page tapped: TEMPO 123 lit, SWING 58%, LENGTH 16 as knobs; HOME NEXT TAB and ANY KEY TAP TEMPO in the bottom band, TAP TEMPO 123 under them](img/screen-tempo.png "TEMPO, tapped")

From HOME's terricons, HOME again shows the song's time as knobs: **TEMPO** (K1, 30 to 300 BPM, the whole song's,
or this pattern's alone: PATTERN'S under the knob, below), **SWING** (K2, the selected track's, grey while it is the pattern's) and **LENGTH**
(K3, the selected track's steps, 1 to 64: one at a time up to 16, then 32 and 64 at once; any other length with SEQ held and a white key). They are the knobs HOME's terricons and step mode have too (section 5),
shown here. HOME again opens PATTERN.

**SPEED.** Turn K4 here (or on HOME or the grid): the selected track's step is a 16th (as it comes), an 8th, a
quarter or a half (SPEED 1/8). A slower track plays each step for longer, its notes as long with it. A
64-step track at 1/2 lasts 32 bars, against four for a 16th's: a slow pad, a bass line in eighths, a chord a bar.
The pattern lasts as long as its slowest track, so a queued pattern waits for it. SPEED is saved with the pattern.

**Double, half.** Hold SEQ and turn K3 here (or on HOME or the grid), a detent at a time. To the right the selected
track doubles: LENGTH 16 becomes 32, and steps 1 to 16 come again as 17 to 32, with their notes, locks, conditions
and sounds (DOUBLE 32), up to 64 steps. Whatever was past the length is written over. To the left it halves (HALF 8):
the steps past the new length stay, unplayed, as LENGTH leaves them. HOME + SEQ undoes it, back to the length before
SEQ was pressed.

**Tap tempo.** On this page every key taps the tempo instead of playing (no note, no MIDI out). Tap along with the
beat: the first two taps say TAP AGAIN; from the third, TEMPO is the taps' average over the last four beats, shown as
TAP TEMPO and the BPM. Keys pressed within 200 ms of each other (a chord) are one tap, and a beat a quarter longer or
shorter than the one before starts the count again from the last tap: a tune played here by mistake leaves the tempo
alone. A pause longer than 2.5 s starts a new count. The tempo stays within 30 to 300 BPM, and a playing
song follows it at once. SAVE keeps it, as it keeps TEMPO turned. A key held from another page still lets its note go;
HOME held with a white key still picks a pattern. While Terykons follows a MIDI clock in, the clock leads: a tap says
TEMPO MIDI CLOCK and changes nothing.

### PATTERN (HOME a third time)

![The PATTERN page: the tabs HOME, TEMPO, PATTERN, SONG, PATTERN open; PATTERN 2; four knobs: SOUND OWN, MIXER SONG in grey, EFFECT OWN, TEMPO OWN; under them SONG EVERY PATTERN'S and OWN THIS PATTERN'S ALONE; HOME NEXT TAB and HOME + SEQ UNDO in the bottom band; a small square by P02 in the header](img/screen-pattern.png "PATTERN")

Every pattern plays with the song's sounds, mixer, effect and tempo until you give it its own. Each knob here gives
the pattern playing one part. Turn it right for OWN, left for SONG.

| Knob | Part | What it holds |
| --- | --- | --- |
| K1 | SOUND | All eight tracks' sounds: engine and sound pages, filter, LFO, ENV; and VOICES |
| K2 | MIXER | Each track's VOL, SEND, PAN, WIDTH, FILTER and RESONANCE |
| K3 | EFFECT | HALL, TAPE and ECHO; turned right once more, +MASTER: MASTER, GLUE and EQ too |
| K4 | TEMPO | The BPM |

**OWN** begins as what you hear, so nothing jumps. From then on the usual pages, presets and MIDI controllers change
that part in this pattern alone. **SONG** gives the part back to the song at once. Turned left by mistake? Turn the knob right
again before you change anything else, and the pattern's own returns as it was. HOME + SEQ undoes a turn either way.

The pattern's own comes in on its first step. The song's returns with the next pattern that has none, on that one's
first step. A note still ringing then keeps its sound until it ends or its track plays again.

A small square marks such a pattern: by its number in the header, and in the list while HOME is held. Copy, paste,
reload, undo and the computer's backup take its own parts along with the steps. Clearing the pattern gives them all
back to the song. The demos come with all four parts, +MASTER too, of their own.

K3 has three places: SONG, OWN and **+MASTER**. At +MASTER the pattern keeps MASTER's DRIVE, WARMTH, MIX and GAIN, GLUE's four
knobs and EQ's four knobs as well, so one pattern can be pressed hard while the next one stays open.

Mutes and the MASTER knob on the panel are always the song's. SWING, LENGTH, SPEED, locks and SIDECHAIN are
always the pattern's.

Terykons 1.1.1 and 1.2.0 open a pattern with its own SOUND or MIXER with every step and lock, and play it with the song's.
Its own parts are still there back in 1.3, unless you saved the pattern again in the older version. In the same way 1.3 to
1.6.1 play a pattern saved with +MASTER with the song's MASTER, GLUE and EQ, and everything else as it is.

### SONG (HOME a fourth time)

![The SONG page: the tabs HOME, TEMPO, PATTERN, SONG, the last open; four rows: 1 P1 playing (a triangle, 1/2), framed; 2 P2 X1 with D1 to D4 hollow (muted); 3 P3 X1; 4 P4 X1; then END LOOP and WHITE KEYS ADD A ROW; the knobs PATTERN 1, REPEAT X2, AT END LOOP, MOVE ROW 1; BLACK 1-8 MUTE OCT+ ADD OCT- DEL in the bottom band](img/screen-song.png "SONG")

A song is a list of up to 64 rows. Each row is a pattern, how many times it plays (1 to 32) and the tracks muted
while it plays. The rows play from the top down; after the last, the first again (LOOP), or the FM-1 stops (STOP).

**Making one.** The cursor (the frame) starts on END. A white key there adds a row with that pattern, and the cursor
stays on END for the next one: press 1, 1, 2, 3 and there are four rows. SELECT moves the cursor. On a row:

| Control | What it does |
| --- | --- |
| A white key | The row's pattern |
| Black keys 1–8 | S1 to S4, D1 to D4 muted in this row, or on again (a hollow square: muted) |
| K1 PATTERN | The row's pattern, 1 to 16 |
| K2 REPEAT | How many times it plays, X1 to X32 |
| K3 AT END | LOOP (the first row again) or STOP |
| K4 MOVE | The row up or down |
| OCT+ | A copy of the row after it |
| OCT- | The row deleted; held for about a second, every row |
| HOME + SEQ | The last delete, clear or take undone; again, done again |

**Playing.** PLAY on SONG plays the song from the cursor's row (from END: from the first). The row's pattern and its
mutes come in on the very first step. Each pattern plays to its end, as a queued one does, and the next row follows.
The row playing has a triangle and counts its times (2/4); the list follows it while nothing is touched. The song goes
on whatever page you open, and rows can be changed as it plays: the mutes of the row playing at once, its pattern the
next time it comes, the other rows when they come. PLAY stops; PLAY on SONG again starts from the cursor. A MIDI
Start from a computer while SONG is open starts the song too.

PLAY on any other page plays the pattern or the chain, as before. A pattern picked by hand (HOME and a white key,
HOME + K4, a program change) ends the song, and that pattern plays on.

While the song plays, the mixer's mutes and solos are put aside: each row says what is muted. MIXER's mutes still
work on top of the row's; when the song stops, the mixer is as it was before it.

Stopped on SONG, the cursor's row waits ready: its pattern in the header after > (>3). Nothing you hear changes
before PLAY.

**Recording a song live.** On SONG press REC (the header's dot red), then PLAY: the pattern or the chain plays, the
white keys pick patterns and the black keys 1–8 mute tracks, as on stage. Each time a pattern has played, it becomes a
row (the same pattern with the same mutes again: one more time). A mute pressed in the first half of a pattern counts
for that pattern, in the second half for the next one; REC pressed while a pattern plays, the same. The rows are
written from the cursor on; those below it are replaced once the first is written. PLAY or REC ends the take (SONG REC
5 ROWS), the cursor back on its first row. HOME + SEQ undoes it.

**Saving.** The song is one per FM-1, kept in a place of its own in the flash. SAVE keeps it, and it is saved by
itself, as the settings are, once the FM-1 is stopped and left alone; SAVE is lit while it has changes not saved. The
computer's backup (section 9) has it as `song`. Terykons 1.4 and older know no song and leave it alone: back on 1.5,
it is there.

### OSC (EDIT)

EDIT opens the selected track's sound from any page: the sound page shown last for that track, OSC the first time.
The first sound page has the engine's three main parameters, as on Plaits: **TIMBRE** (K1), **MORPH** (K2) and
**HARMONICS** (K3). What each does depends on the engine: section 6. They start at 65, 50 and 75.

K1 to K4 are drawn as small knobs, in the Octatrack's manner: a thin ring, nine ticks over its travel (lighter up to the
value; a centred control's middle tick longer), a pointer that eases to the value; the name above, the value under,
and a mode under that when it matters (AUX, WORDS, DX). They are grey and white; the knob being turned lights in the
theme's colour for a moment. Above them are the tabs, the track and its engine, and at the right a compact live engine
icon. Terykons draws each engine's icon as a neon picture in the engine's own colour (the engines' poster is in
section 6). The icon moves with its knobs and its notes: WAVESHAPE's ribbons fold further as TIMBRE goes up, FM 2-OP's
loops bend with INDEX and multiply with RATIO, CHORDS stacks a plane for each note of its chord, a kick's rings jump
out at each hit, a snare bursts into rays. Lines that cross grow brighter, as neon does. Each icon keeps inside its box
with a margin, never cut by its edge. A drum's DRUM, SHAPE and CLICK pages show it the same way.

![ALGO turned: SPEECH's splash, its icon alive, its name and its line](img/screen-splash.png "The engine's splash")

**The splash:** turning ALGO shows the new engine for a moment over the page: its icon, its name and its line. At
its top left, CPU and five bars say how heavy the engine is to render: one bar for SPEECH or SYN KICK, five for FM
2-OP and PARTICLE, amber at four and red at five. It is a guide, measured in the simulator: four voices of a
five-bar engine with the effect on may not all fit (section 11).

![SPEECH's OSC page: SPECIES 65, PHONEME HOTEL, BANK NATO](img/screen-speech.png "Values by name")

**Values by name.** Where a knob picks one of a list, the screen shows what it picks, not a number (CHORD, FM 2-OP's
RATIO, WAVETABLE's BANK and TERRAIN's terrain are still 0 to 100). On a 6-OP FM
bank, HARMONICS is PATCH and shows the patch's name (SOLID BASS, CS 80) until its own pages are changed (then a
number, the patch CUSTOM). On SPEECH, HARMONICS shows the bank: VOWELS, SAM and LPC (sung vowels and phonemes), then
the word banks COLORS, NUMBERS, LETTERS, NATO and SYNTH (and, WORD BANK at 6, TERYKONS: its own UKRAINE, WIN,
GRAVCODE and DEVELOPMENT); in a word bank, MORPH shows the word it speaks (RED, ALPHA, MACHINE). A lock shows its
value the same way, and a screen reader hears it.

### Advanced sound pages

EDIT steps through the engine's extra controls, then a synth track's FILTER, FLT MOD, CHARACTER, SUB and UNISON (below),
then OUTPUT, and round to OSC. Hold EDIT and turn SELECT to jump through them either way. The tabs name them all: OSC,
SHAPE, DETAIL, MIX, FILTER, FLT MOD, CHARACTER, SUB, UNISON and OUTPUT on an engine with the most, in a window when they
do not fit, with the page's place out of all of them (out of 9 or 18 on a six-op bank).

**AUTO.** Every extra control starts at **AUTO**: it follows the engine's main knobs (Plaits' macros), so the engine
sounds as it does on Plaits. A turn gives the control a value of its own, which replaces its part of the macro (a 0 to
100 or centred control leaves AUTO at its middle). Turn it left past its lowest value to restore AUTO; there it stays. An AUTO knob
shows its ring alone, no pointer, and AUTO as its value. Most extra controls go from 0 to 100; a centred one (± below)
from -50 to +50; a few are switches (ON or OFF) or steps. They come up to four to a page, on SHAPE, DETAIL and MIX in that
order:

| Engine | Extra controls |
| --- | --- |
| WAVESHAPE | AUX FOLD, BIAS ± |
| FM 2-OP | FINE ±, PHASE FB, AMP FB, SUB INDEX |
| ANALOG | PULSE, SYNC, SAW SHAPE, SAW LEVEL, SQR LEVEL, AUX SYNC |
| MODAL | DENSITY, CUTOFF, EXCITE Q, ACCENT |
| GRAIN | BLEED, FORMANT 2, BALANCE, Z CUTOFF, Z SHAPE, Z FORMANT |
| ADDITIVE | SLOPE, EVEN, ODD |
| WAVETABLE | STEPPED, SLEW (how fast the position in the table follows; 0 holds it), PHASE |
| CHORDS | REGIST, TABLE MIX, VOICE 1 to VOICE 5 |
| SPEECH | SPEED ±, PROSODY, REPLAY (ON/OFF), WORD BANK (VOWEL, 1 to 6; 6 is TERYKONS, its own words) |
| SWARM | BURST (ON/OFF), GRAIN TUNE, LINEAR FM |
| NOISE | FILTER, CUTOFF ±, BAND 2 ± |
| PARTICLE | RESONANCE, DIFFUSE, SIZE |
| STRING | DENSITY, CUTOFF, EXCITE Q, PLUCK, ACCENT, NONLINEAR ± |
| KICK on a synth track (older patterns) | PUNCH, SWEEP, DRIVE, ALT TONE, ALT DECAY, ALT DIRT, ALT PUNCH, ALT SWEEP |
| SNARE on a synth track (older patterns) | ALT TONE, ALT DECAY, ALT SNAPPY |
| HI-HAT on a synth track (older patterns) | ALT TONE, ALT DECAY, ALT NOISE |
| VA VCF | PULSE, SUB, POLES, DRIVE, WAVE |
| PHASE DIST | WAVE, ALT AMOUNT, ALT PULSE, FINE ± |
| TERRAIN | Y OFFSET ±, ASPECT, X SCALE, ROTATE |
| STRING MCH | CUTOFF, ENSEMBLE, DEPTH, RESONANCE, SPREAD, VOICE 1 to VOICE 4 |
| CHIPTUNE | CLOCK (ON/OFF), ENVELOPE ±, BASS ENV, ARP MODE (UP, DOWN, UP/DOWN, RANDOM), ARP RANGE (1, 2, 4), BASS TUNE ± |

The word under a knob says what it works through. **AUX**: the engine's second output, heard through OUTPUT's AUX MIX
(WAVESHAPE's AUX FOLD, GRAIN's Z controls, PHASE DIST's ALT AMOUNT and ALT PULSE, and, in an older pattern, the ALT controls of KICK, SNARE
and HI-HAT). **WORDS**: SPEECH's word bank; SPEED and PROSODY act on its words. **CLOCK**: CHIPTUNE's ARP MODE and ARP
RANGE work with CLOCK on. **DIFFUSE**: PARTICLE's SIZE works with DIFFUSE up. **DX**: a six-op patch's own value.

**OUTPUT**, a synth track's last page: **TUNE** (K1, from the middle: a half semitone a step, up to 25 semitones either
way), **LEVEL** (K2, 0 to 100 %) and **AUX MIX** (K3, 0 to 100 %). AUX MIX blends in Plaits' second output: a second
drum model (KICK, SNARE, HI-HAT), FM 2-OP's sub-oscillator, another waveform. It starts at TUNE 0, LEVEL 100 and AUX MIX
0. A drum track's OUTPUT has **LEVEL**, **ACCENT** (how hard each note strikes the drum, 0 to 100 %) and **HOLD** (ON or
OFF: on, the drum sounds on while its key is held) instead, after its DRUM, SHAPE and CLICK pages; they start at 100,
100 and OFF.

**6-OP FM 1, 2 and 3.** QUICK shows OSC, ROUTING, OP OSC, FILTER, FLT MOD, CHARACTER, SUB, UNISON and OUTPUT.
On OP OSC turn K4 to choose an operator without editing the sound. Each track remembers its operator and view until restart.
Hold EDIT and turn K4 right for DEEP or left for QUICK. DEEP adds nine pages between OP OSC and FILTER.
On other tracks EDIT + K4 with no step held changes nothing and reminds you: SLIDE, HOLD A STEP FIRST.
All 151 DX controls remain available. The first DX edit makes an editable copy and reaches held notes.
Changing PATCH on OSC resets the operator edits. DX envelopes use rates and levels. COARSE zero reads 0.5 in RATIO mode.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| OSC | BRIGHTNESS | ENVELOPE | PATCH | LEVEL |
| ROUTING | ALGORITHM | FEEDBACK | KEY SYNC | TRANSPOSE |
| OP 1–6 OSC | LEVEL | COARSE | FINE | OP 1–6 |
| FM LFO | LFO RATE | LFO DELAY | LFO WAVE | LFO SYNC |
| FM DEPTH | PITCH MOD | AMP MOD | PM SENSE | — |
| PITCH RATE | RATE 1 | RATE 2 | RATE 3 | RATE 4 |
| PITCH LEVEL | LEVEL 1 | LEVEL 2 | LEVEL 3 | LEVEL 4 |
| OP TUNE | MODE | DETUNE | ENABLE | VEL SENSE |
| OP RATES | RATE 1 | RATE 2 | RATE 3 | RATE 4 |
| OP LEVELS | LEVEL 1 | LEVEL 2 | LEVEL 3 | LEVEL 4 |
| OP KEYS | BREAKPOINT | L DEPTH | R DEPTH | RATE SCALE |
| OP CURVES | L CURVE | R CURVE | AM SENSE | — |
| FILTER | CUTOFF | RESONANCE | TYPE | ENV AMT |
| FLT MOD | ENV AMT | KEY TRACK | VEL | CUTOFF |
| CHARACTER | DRIVE | TYPE | DRIFT | SUB |
| SUB | LEVEL | WAVE | OCTAVE | DRIVE |
| UNISON | UNISON | DETUNE | SPREAD | VOICES |
| OUTPUT | TUNE | LEVEL | AUX MIX | CUTOFF |

**K4 shortcuts** include LEVEL on drum DRUM, SHAPE and CLICK, CLICK on drum OUTPUT,
SUSTAIN on ENV, RELEASE on ENV 2, CUTOFF on LFO, PAN on MIXER, RELEASE on SIDECHAIN, DEPTH on SC TIME,
DIFFUSE on HALL, HALL on TAPE and ECHO, GAIN on MASTER, GATE on ARP, RATE on ARP 2, VOL on PAN and the mixer's FILTER,
and SPEED on HOME, SEQ and TEMPO. On GLO's pages past the first K4 steps through
them, MIDI to DEBUG.

SAVE and a preset keep all of it: the extra controls, the operator edits and OUTPUT (section 9).

![The sound page's knobs](img/sound-dials.png)
![The first FM operator](img/sound-op1.png)

### FILTER, FLT MOD (EDIT)

![CHORDS' FILTER page: CUTOFF 880 Hz, RESONANCE 60, TYPE LP; its tabs SHAPE, DETAIL, FILTER, FLT MOD, 4/9](img/screen-filter.png "FILTER")

The graph previews the filter at C4 and full velocity. The vertical line marks cutoff. The horizontal marker shows the sweep from ENV AMT. Nonlinear models are approximate.

Each synth track (S1 to S4) has a filter of its own after its engine: each voice goes through it, before the track's
envelope (ENV) shapes its level. It is a state-variable filter, 12 dB an octave, as in Mutable Instruments' modules
(stmlib's): clean, its resonance up to a near ring; or one of three low-pass models of other characters (LADDER, ACID,
DIRTY, below). EDIT reaches its two pages after the engine's own and before OUTPUT:

| Page | Knob | Parameter | Range |
| --- | --- | --- | --- |
| FILTER | K1 | CUTOFF | 19 Hz to 19.9 kHz, shown in Hz (as it sounds on C4, the envelope and the LFO aside) |
| FILTER | K2 | RESONANCE | 0 (none) to 100 (ringing) |
| FILTER | K3 | TYPE | LP (low-pass), BP (band-pass), HP (high-pass), then the models LADDER, ACID, DIRTY (each a low-pass) |
| FLT MOD | K1 | ENV AMT | -50 to +50: the envelope's share of the cutoff, up to 8 octaves either way at the envelope's top (0: none) |
| FLT MOD | K2 | KEY TRACK | 0 to 100 %: the cutoff following the note from C4 (100: a note an octave up, the cutoff an octave up) |
| FLT MOD | K3 | VEL | 0 to 100 %: the note's velocity on the cutoff (100: a note at velocity 0 four octaves darker, one at 127 at CUTOFF itself; 0: none) |

![FLT MOD: ENV AMT +30, KEY TRACK 50, VEL 0](img/screen-flt-mod.png "FLT MOD")

- **Open, it is not there.** As it comes, LP with CUTOFF at the top, no ENV AMT, KEY TRACK or VEL, the LFO elsewhere,
  the filter is not run at all: the sound passes untouched, sample for sample, and it costs nothing. A turn of any of
  them (or a TYPE other than LP) brings it in.
- **The envelope** is the track's own (ENV): ENV AMT up, each note opens the filter as it begins and closes it as it
  decays and is let go (a pluck, an acid line); down, the other way. It closes down to ENV 2's SUSTAIN: at 0 all the
  way while the key is still held, with CURVE EXP quickly at first.
- **Velocity** (VEL): the harder a note, the brighter. VEL takes the cutoff down, up to four octaves at 100, and
  each note's velocity brings it back up, all the way at 127. GLO's VELOCITY OFF plays every note at 100, a little
  darker than CUTOFF. A step's VELOCITY works the same way, so accents open the filter.
- **The LFO** has CUTOFF as a fourth destination (MOD's LFO DEST: TIMBRE, MORPH, PITCH, CUTOFF): at full depth four
  octaves either way.
- **Locked on a step** (section 5): CUTOFF, in Hz as it locks (LOCK CUTOFF 1.2K), RESONANCE, TYPE, and FLT MOD's ENV
  AMT, KEY TRACK and VEL.
- **Part of the track's sound:** SAVE keeps each track's, a user preset holds it, a factory preset brings its own (open in the four
  original sounds of each engine). A sound saved by a Terykons before 0.52 loads with the filter open, and settings from before 0.52 have each track's
  open. A step's own sound (section 5) plays with its own filter. A Terykons before 0.62 does not load a sound saved
  with VEL.
- **A drum track has none** here: its filter is the mixer's (FILTER on SEL, below), as every track's.

**The models.** Past HP, TYPE has three low-pass filters of other characters. CUTOFF is where each one's resonance
peaks, as the LP's, and each is about as loud as the LP (within a few dB, more with a lot of sound above the cutoff,
which the steeper ones take away):

| TYPE | Character |
| --- | --- |
| LADDER | Four stages, 24 dB an octave, as a transistor ladder: rounder and darker than the LP, its resonance a deep, smooth ring that never quite whistles. It gives back most of the bass its resonance takes, and grows warm only when pushed loud |
| ACID | Three stages heard, 18 dB an octave: brighter. Its resonance comes in sooner and saturates soon, a squelch, and thins the bass as it rises: for acid lines (ENV AMT up, a short DECAY, accents through VEL) |
| DIRTY | The state-variable filter with its ring clipped: the more resonance, the more it growls and breaks up, keeping its level; near the top it almost sings by itself |

- **A step's lock** holds any of the six (LOCK TYPE ACID).
- **On the FM-1** four voices through LADDER or ACID cost about 2 % more of the CPU than through the LP, through DIRTY
  1 %.
- **Kept as an LP and its model:** a Terykons before 0.72 does not load a sound saved with one (as with CHARACTER), and
  reads such a track in its settings as an LP; a step locked to a model plays HP there.

### CHARACTER, SUB (EDIT)

![CHORDS' CHARACTER page: DRIVE 40, TYPE TUBE, DRIFT 30, SUB 0 on K4; its tabs FLT MOD, CHARACTER, SUB, 6/9](img/screen-character.png "CHARACTER")

Each synth track (S1 to S4) can colour its sound before its filter: each voice gets a sub-oscillator under its note
and then a drive, and its pitch can wander slightly, as an analogue synth's does. The order is the engine, then SUB, then
DRIVE, then the FILTER, then the envelope (ENV). EDIT reaches the two pages after FLT MOD (UNISON, below, comes next):

| Page | Knob | Parameter | Range |
| --- | --- | --- | --- |
| CHARACTER | K1 | DRIVE | 0 (none) to 100 %: how hard the voice is pushed into the TYPE's curve |
| CHARACTER | K2 | TYPE | WARM (a soft, even clip), TUBE (uneven: it adds the second harmonic, round and full), TAPE (soft, its highs rounded off the harder it is driven), DIRTY (a hard clip: buzzing, edgy) |
| CHARACTER | K3 | DRIFT | 0 (none) to 100 %: each voice's pitch (up to about 6 cents, and each note up to 3 more apart from the others), timbre and cutoff wandering slowly, each voice its own way |
| SUB | K1 | LEVEL | 0 (none) to 100 % (as loud as the engine at full; 50: a quarter of that). OUTPUT's LEVEL does not turn it down |
| SUB | K2 | WAVE | SINE (a clean low end), TRIANGLE (a little brighter), SQUARE (hollow and strong) |
| SUB | K3 | OCTAVE | -1 or -2: one or two octaves under the note |

K4 on CHARACTER turns SUB's LEVEL, and K4 on SUB turns DRIVE.

![SUB: LEVEL 60, WAVE TRIANGLE, OCTAVE -1, DRIVE 40 on K4](img/screen-sub.png "SUB")

- **At 0, they are not there.** DRIVE, DRIFT and SUB's LEVEL at 0 leave the sound as it was, sample for sample, and
  cost nothing.
- **DRIVE keeps the level.** A sound driven harder grows denser and rounder, neither louder nor quieter: its body
  fills out, its peaks no higher than the sound's own. Each track's sound is measured as it plays and DRIVE's is brought to its loudness, loud
  sounds and quiet ones alike, so turning DRIVE changes the colour, not the volume, and you can compare it with the
  sound undriven. A plucked sound (STRING, MODAL) is held up by DRIVE as it dies away: its attack comes out a little
  softer.
- **High notes stay clean.** DRIVE's curve works at twice the sound's rate: what it makes above the highest pitch the
  FM-1 can play is taken away before it can fold back into the sound as tones that are not the note's (the grit of a
  digital drive). On WAVESHAPE at C5 with DRIVE at 100, WARM leaves such tones at -40 dB where a curve at the sound's
  own rate leaves them at -22, and DIRTY at -40 where it leaves them at -17. It costs the FM-1 time: a voice driven
  takes about 2 to 3 % more of it.
- **SUB before DRIVE and the FILTER**: the filter shapes it with the rest of the voice, and DRIVE colours the two
  together. A SQUARE driven is a classic thick bass.
- **No locks** on these pages: a step held and a knob turned says LOCK NOT ON THIS PAGE. A step's own sound (section 5)
  plays with its own CHARACTER and SUB.
- **Part of the track's sound:** SAVE keeps each track's, a user preset holds it, and a Club, Warm or Industrial factory
  sound brings its own (each engine's four original sounds bring none: see Sound presets, section 9). A sound
  saved by a Terykons before 0.72 loads with none, and settings from before 0.72 have none on each track. A sound
  saved with them is one a Terykons before 0.72 does not load; one saved with all of them at 0 it still does.
- **A drum track has none.**

### UNISON (EDIT)

![UNISON: 2 voices a note, DETUNE 40, SPREAD 70, the track's VOICES 2 on K4](img/screen-unison.png "UNISON")

A synth track can play each note on a stack of its voices at once, each a little apart in pitch and in place, for the
thick, wide sound of a classic unison. EDIT reaches the page after SUB and before OUTPUT:

| Page | Knob | Parameter | Range |
| --- | --- | --- | --- |
| UNISON | K1 | UNISON | OFF, 2, 3 or 4: the voices each note takes |
| UNISON | K2 | DETUNE | 0 to 100 %: the stack's voices apart in pitch, its outer two up to 50 cents either way, finer near 0 (25: 3 cents, 50: 12, 75: 28) |
| UNISON | K3 | SPREAD | 0 (every voice at the track's PAN) to 100 % (its outer two at the far left and right) |
| UNISON | K4 | VOICES | the track's VOICES, as on GLO |

- **The voices are the track's own.** A stack takes them from the track's VOICES (GLO, or K4 here), so as many notes
  play at once as stacks fit in them: VOICES 4 with UNISON 2 plays two notes of two voices each; VOICES 4 with UNISON
  4, one note of four, as MONO does (the last note held wins). With fewer VOICES than UNISON, a stack has as many as
  the track, and UNISON shows grey. The FM-1 has four synth voices in all, every track MONO at first: for a stack, set
  another track's VOICES lower or OFF (K4 says NO VOICE FREE when none is free). A stack costs the CPU what as many
  voices playing a chord cost, no more.
- **As loud as one voice.** Each voice of a stack plays at 1/√ of their number, so a held note is as loud as it was
  alone (within a dB), only thicker and, with SPREAD, wider. Its first moment varies a little from note to note, as
  the voices meet each other in a different phase each time.
- **DETUNE starts at 40 %** when UNISON comes on from OFF with DETUNE at 0: voices at one pitch exactly do not beat
  but hollow the sound out, and can take half of it away.
- **SPREAD** places the stack about the track's PAN: a track panned to one side keeps its stack there. WIDTH still
  widens the track as a whole, and DRIFT has each voice of a stack wander its own way.
- **No locks** on this page; a step's own sound (section 5) plays with its own UNISON.
- **Part of the track's sound:** SAVE keeps each track's, a user preset holds it, and some Club, Warm and Industrial
  factory sounds bring theirs (most leads and synths: heard once the track has the VOICES). A sound or settings from before 0.72
  have UNISON OFF, and a Terykons before 0.72 does not load a sound saved with UNISON. UNISON OFF leaves the sound as
  it was, sample for sample.
- **A drum track has none.**

### DRUM, SHAPE, CLICK (EDIT, on a drum track)

![A kick's DRUM page: TUNE +1.5, DECAY 55, TONE 40; its tabs DRUM, SHAPE, CLICK, OUTPUT](img/screen-drum.png "The DRUM page")

![A kick's SHAPE page: PUNCH 100, SWEEP 60, DRIVE 20](img/screen-shape.png "The SHAPE page")

![A kick's CLICK page: CLICK 75, COLOR 3.8K (Hz), K3 empty](img/screen-click.png "The CLICK page")

![A snare's CLICK page: CLICK 0, COLOR 2.0K, BODY 60](img/screen-body.png "A snare's BODY")

On a drum track EDIT opens three pages of the drum's own knobs instead of OSC, then OUTPUT (its tabs DRUM, SHAPE,
CLICK, OUTPUT):

- **DRUM:** **TUNE** (K1, from the middle: a half semitone a detent, up to 25 semitones either way, on every note the
  track plays), **DECAY** (K2), **TONE** (K3).
- **SHAPE:** a kick's **PUNCH** (the pitch's jump at the attack), **SWEEP** (the body's pitch bending with its own
  level; on SYN KICK the sweep's time) and **DRIVE** (overdrive; on SYN KICK its dirt); a snare's **SNAPPY** (the
  snares' noise against the drum), **DRIVE** and **DRIVE OUT** (how loud it comes out of the drive); a hi-hat's
  **NOISE** (noise against the metal), **DRIVE** and **DRIVE OUT**.
- **CLICK:** a short burst of noise on every hit, over the drum's own sound, the same on each hit as a sample's (about
  3 ms). **CLICK** (K1) is its level, 0 to 100 %; at 0 (as it comes) there is none and the drum sounds as it always
  did. **COLOR** (K2) is its pitch, shown in Hz: 400 (a knock) to 10.0K (a tick), 2.0K in the middle. The hit's
  velocity and ACCENT reach it too. K3 is a snare's BODY and HI HAT's CLEAN (below); a kick's and RING HAT's is empty.
  - **A deep kick's attack:** a kick's TONE filters its own attack away with its top, so at a low TONE the kick has
    almost no click. CLICK comes after that filter (and after DRIVE), so a deep, dark kick can still cut through: on a
    kick at TONE 20, CLICK 25 is a touch, 50 a clear click, 75 as clicky as a club record's, 100 more than most.
  - On a snare or a hi-hat it is a sharper attack, and SHAPE's DRIVE and DRIVE OUT take it with the rest of the drum.
- **BODY** (K3 on CLICK, a snare's: SNARE and SYN SNARE): the drum under the snares. SNAPPY doesn't add the snares'
  noise to the drum, it trades one for the other, so a snare with SNAPPY high has almost no drum left (ZALIZNE, SNAPPY
  90: its drum 23 dB under the crack). BODY gives back what SNAPPY took, half of it at 50 and all of it at 100, the
  snares as loud as they were (ZALIZNE at BODY 100: 2.5 dB under). At 0, as it comes, the snare sounds as it did.
- **CLEAN** (K3 on CLICK, HI HAT's): its VCA linear. HI HAT is the 808's, with a VCA that overdrives one half of the
  wave and all but silences the other, which puts a fizz over the whole top. At CLEAN 100 the fizz is gone (above 8
  kHz a third of what it was) and the hat as loud; at 0 it is the 808's. RING HAT's VCA is linear already.
  - **A hi-hat's TONE** moves its band from 150 Hz to 9.6 kHz, so a hat lives in the top quarter (TONE 75 to 100); at
    70 its band is at 2.7 kHz and it clangs. The kit's hats (D3, D4) come at TONE 85 and CLEAN 100.
- CLICK, COLOR, BODY and CLEAN are part of the drum's sound: kept by SAVE, held by a user preset and by the Club, Warm and Industrial
  drums (the four original sounds have none of them), and locked on a step. Sounds and settings saved before 0.60 load with no click, and before 0.61 with
  BODY and CLEAN at 0, sounding as they did; a Terykons before 0.60 plays a drum saved with a click without it, and one
  before 0.61 without its BODY or CLEAN.

### MOD (LFO)

![The MOD page: LFO RATE 50, LFO DEPTH 40, LFO DEST TIMBRE](img/screen-mod.png "The MOD page, the LFO's depth up")

Each synth track has its own LFO: a sine, free-running (a note doesn't restart it). The page shows the selected
track's:

| Knob | Parameter | Range |
| --- | --- | --- |
| K1 | LFO RATE | 0.05 Hz to 20 Hz (50: 10 Hz) |
| K2 | LFO DEPTH | 0 (off) to 100 |
| K3 | LFO DEST | TIMBRE, MORPH, PITCH or CUTOFF (the track's filter); one step selects the next destination |
| K4 | CUTOFF | the track's filter, as on FILTER |

DEST selects what the LFO changes; DEPTH sets how much. At full depth it sweeps TIMBRE or MORPH by half their range
either side of the knob, the pitch by 2 semitones either side, or the filter's cutoff by four octaves either side (on
CUTOFF with some DEPTH the filter runs, even open). It starts at RATE 50, DEPTH 0 (off).

**Part of the track's sound.** SAVE keeps each track's, a user preset holds it, and a factory preset brings its
own (RATE 50, DEPTH 0 in most). LFO RATE and LFO DEPTH can be locked on a step (section 5), DEST not. A drum track has
none: its MOD page reads THE LFO IS S1-S4'S, and a knob turned there says LFO S1-S4 ONLY.

**Older files.** A preset saved by a Terykons before 0.37 leaves the track's LFO as it is; settings from before 0.37,
with one LFO for all the voices, give it to each synth track. Settings saved when DEST was a knob from 0 to 100 keep
its meaning: 0–33 TIMBRE, 34–67 MORPH, 68–100 PITCH (CUTOFF is stored past them, as 101). A Terykons before 0.52
does not know CUTOFF: it does not read settings saved with it there, and starts as it comes.

On 6-OP FM, MORPH (ENVELOPE) changes the DX patch's envelope timing, which may be subtle or inaudible once a patch has settled or
decayed. TIMBRE and PITCH are the useful destinations for continuous brightness or pitch modulation.

### ENV (ENV)

![The ENV page: ATTACK 200 ms, DECAY 1000 ms, RELEASE 1200 ms](img/screen-env.png "The ENV page")

The graph follows both ENV pages, including the values locked on a held step. The plateau marks the held note. The time axis is compressed so short stages remain visible.

Each synth track has its own envelope, which shapes the level of its voices (and, with FLT MOD's ENV AMT, its
filter). ENV shows the selected track's, its knobs the times in ms; ENV again, ENV 2:

| Page | Knob | Parameter | Range |
| --- | --- | --- | --- |
| ENV | K1 | ATTACK | 0 to 2 s, in steps of 20 ms (RANGE SHORT: 0 to 200 ms, in steps of 2 ms) |
| ENV | K2 | DECAY | 0 to 2 s, down to SUSTAIN (SHORT: 0 to 200 ms) |
| ENV | K3 | RELEASE | 0 to 4 s, after the key is let go (SHORT: 0 to 400 ms) |
| ENV 2 | K1 | SUSTAIN | 0 to 100 %: the level a held note stays at after DECAY |
| ENV 2 | K2 | CURVE | LIN: DECAY and RELEASE fall in a straight line, at their end in their time; EXP: they fall by a factor, as a plucked string does, to -60 dB in their time |
| ENV 2 | K3 | RANGE | LONG: the times above; SHORT: a tenth of them, ATTACK and DECAY in steps of 2 ms, RELEASE 4 ms: a tick, a click, a tight pluck |

![ENV 2: SUSTAIN 30, CURVE EXP, RANGE LONG](img/screen-env-2.png "ENV 2")

It starts at ATTACK 10 (200 ms), DECAY 50 (1 s), RELEASE 30 (1.2 s), SUSTAIN 70, LIN and LONG: the envelope as it always
sounded.

- **A pluck:** ATTACK 0, a short DECAY, SUSTAIN 0, CURVE EXP. The note falls away while the key is still held; with
  ENV AMT up the filter closes with it, an acid line.
- **A tick:** a pluck with RANGE SHORT and DECAY 2 to 10 (4 to 20 ms). ATTACK 1 to 3 (2 to 6 ms) takes the click off a
  hard start.
- **An organ:** SUSTAIN 100. A held note stays at its full level; DECAY does nothing.
- **SUSTAIN turned while a note holds** takes its level there in about 10 ms, without a click.

Like the LFO it is part of the track's sound (SAVE, a user preset; a factory preset brings its own), and all six
can be locked on a step: a step's lock reaches the notes playing too, a long ATTACK on one step, a short RELEASE,
SUSTAIN 0 or RANGE SHORT on another. A drum track has none: its drums decay by their own DECAY; its ENV and ENV 2 pages
read A DRUM ENVELOPES ITSELF, and a knob turned there says ENV S1-S4 ONLY.

A sound or settings saved before SUSTAIN, CURVE and RANGE came load with 70, LIN and LONG, as they sounded. An older
Terykons plays a sound saved now at SUSTAIN 70, LIN and LONG; the one that brought SUSTAIN and CURVE does not see a
sound saved with RANGE SHORT. None reads the locks of a pattern with a lock it does not know (SUSTAIN, CURVE, RANGE).

A repeated note restarts the attack from zero even if the previous release is still running. A short 2 ms fade removes
the old level before a nonzero attack. Changing RELEASE during a release updates its remaining fade rate without a
level jump.

> The engines with an envelope of their own play through it, as Plaits' low-pass gate lets them: KICK, SNARE,
> HI-HAT, SPEECH while it speaks a word, and CHIPTUNE with CLOCK ON and its own ENVELOPE turned from the middle. The three 6-OP FM banks keep their DX operator envelopes, with the app's ENV
> applied to their final volume. ENV cannot extend a patch that has already decayed to silence.

On 6-OP FM the DX gate stays high while the app's release fades the output. The voice is reset at zero amplitude before
sleeping, so its old gate/release cannot reappear on the next note. A patch's natural decay while held still exists;
extending RELEASE cannot restore a carrier that has already gone silent.

### MIXER (SEL)

![The mixer playing: the eight tracks a strip each, S1 selected; each with its fader, its meter moving, its send bar, its M and S; VOL, SEND, RETURN below](img/screen-mixer.png "The mixer")

Each fader has a numeric VOL readout. A thin line holds the recent peak for about half a second. The highlighted strip follows SELECT on MIXER, PAN and the mixer filter.

SEL opens the mixer, from every page; SEL again opens PAN (below), then FILTER, SIDECHAIN and SC TIME, then goes back to the
page the mixer was opened on. Each track is a strip, S1 to S4 then D1 to D4:

- **its name**, the selected track's in the theme's colour;
- **its VOL** as a fader: the mixer's own, which a preset never changes (its sound's OUTPUT LEVEL is another, kept
  with the preset);
- **a meter** of its sound beside it, moving as it plays and falling back over 0.6 s; it is taken before SIDECHAIN, so a
  ducked track's meter does not dip;
- **its SEND** as a bar under them: how much of it goes into the echo and the reverb; the track itself is always heard
  whole;
- **M**, lit red while it is muted; **S**, lit in the theme's colour while it is soloed. A track silent (muted, or
  another soloed) has its strip dim.

| Control | What it does |
| --- | --- |
| K1 VOL | the selected track's fader, 0 to 100 (100 as it comes) |
| K2 SEND | how much of it goes into the effect, 0 to 100 % (100 % as it comes; 0: none, the track dry). The track's own sound stays as loud |
| K3 RETURN | how much goes into the reverb: HALL's AMOUNT, the same knob. The echoes are ECHO's AMOUNT: RETURN at 0 leaves them |
| K4 PAN | the selected track's place, as on PAN |
| White keys 1–8 | mute a track (S1 to D4): its steps start no notes and its notes sounding end; again: on. The keys are lit while their track plays, dim while it is muted |
| Black keys 1–8 | solo a track (again: not); several at once. While any track is soloed, only the soloed ones sound, whatever their mutes; the mutes come back as they were once no track is. The keys are lit while their track is soloed. Solos are not saved |
| SELECT | pick the track K1, K2 and K4 are for |

The other keys do not play on the mixer, and the keys mute and solo here in step mode too. A step held on another page
as SEL goes down stays held here: K1 and K2 lock VOL and SEND on it, and its locks show on the selected track's strip
(section 5, Parameter locks). A silent track (muted, or another soloed) shows MUTE at the top of every page and its
row red in step mode; a soloed one shows SOLO. The keys still play a silent track (not through its arpeggiator: with ARP on it stays silent). Live recording goes on while
muted. VOL, SEND and the mutes are saved with the settings (SAVE); settings from before 0.26 have every track sent
whole and none muted.

### PAN (SEL again)

![PAN playing: the eight tracks a strip each, S1 selected at L35; each with its pan pot, its PAN, its sound on the left and on the right, its M and S; PAN L35 below](img/screen-pan.png "PAN")

SEL on the mixer opens PAN: where each track sits between the left and the right. SEL continues to FILTER, SIDECHAIN and SC TIME,
then goes back to the page the mixer was opened on. Each track is a strip, as on the mixer:

- **its name**, the selected track's in the theme's colour;
- **a pan pot**: its pointer up in the centre, at its left end full left, at its right end full right;
- **its PAN** in words: L50 (full left) to L1, C (the centre), R1 to R50 (full right);
- **two meters**, its sound on the left and on the right: both full in the centre, the far one emptier as it moves
  to a side, empty at the end;
- **M** and **S**, as on the mixer.

| Control | What it does |
| --- | --- |
| K1 PAN | the selected track's place, L50 to C to R50 (C as it comes) |
| K2 WIDTH | a synth track's width: OFF (as it comes), 1 to 100 %; a drum track has none |
| K4 VOL | the selected track's fader, as on the mixer |
| White keys 1–8, black keys 1–8 | mute and solo, as on the mixer |
| SELECT | pick the track K1, K2 and K4 are for |

PAN places a track's own sound. What it sends through the effect (SEND) goes in unpanned, in the middle; the
echoes come back in the middle, and the reverb's tail spreads over both sides. The pan is constant power: a track at a side is 3 dB louder on
that side than on either in the centre, and silent on the other, so it sounds as loud moved as it did in the middle.
In the centre a track is untouched, sample for sample. PAN can be locked on a step (section 5: a step held, then
SEL). Saved with the settings (SAVE); settings from before 0.43 have every track in the centre. In USB audio
(section 10) the mix on 1-2 has the pans; each track's own input stays mono.

![PAN, S1 selected: WIDTH 60 % on K2](img/screen-width.png "WIDTH")

**WIDTH** (K2) spreads a synth track's sound between the sides. A copy of the track, 4.5 to 9.5 ms late, is added to
the left and taken from the right. That delay drifts slowly, each track at its own pace. One voice no longer sounds
in a single spot: a pad or a lead spreads like a stereo chorus. Summed to mono, the copy cancels and the track sounds
as it did. A track panned to one side widens on that side alone. WIDTH OFF leaves the track as it was, sample for
sample. WIDTH is saved with the settings (settings from before 0.62 have it OFF) and isn't locked on a step. The
reverb's own width is apart from it.

### FILTER (SEL a third time)

![The mixer's FILTER playing: the eight tracks a strip each, S1 selected at LP 667 Hz, D1 HP 280, D3 LP 3.6K, D4 LP 9.6K, the others OFF; each with its dial, its cutoff, its curve lit as it sounds, its M and S; FILTER LP 667 and RESONANCE 70 below](img/screen-mix-filter.png "The mixer's FILTER")

SEL on PAN opens FILTER: a filter on each of the eight tracks, as a DJ mixer has on its channels, one knob from
low-pass to high-pass. It is the drums' only filter, and the synths' second (after their own, EDIT's FILTER). SEL
again opens SIDECHAIN. Each track is a strip:

- **its name**, the selected track's in the theme's colour;
- **its dial**: up in the centre, OFF; turned left, low-pass, its cutoff going down; right, high-pass, going up;
- **its cutoff** in Hz (OFF in the centre);
- **its curve**: what the filter lets through, from 20 Hz at the left to 20 kHz at the right, the resonance's peak at
  the cutoff; lit as the track sounds, a flat line when OFF;
- **M** and **S**, as on the mixer.

| Control | What it does |
| --- | --- |
| K1 FILTER | the selected track's filter: OFF in the centre; left LP, from 17.6 kHz down to 46 Hz; right HP, from 22 Hz up to 8.4 kHz |
| K2 RESONANCE | its resonance, 0 (none) to 100 (a sharp peak at the cutoff); 30 as it comes |
| K4 VOL | the selected track's fader, as on the mixer |
| White keys 1–8, black keys 1–8 | mute and solo, as on the mixer |
| SELECT | pick the track K1, K2 and K4 are for |

The filter is on the track as on a channel of a mixing desk: after its envelope and its fader (VOL), before its PAN
and what it sends to the effect. Turned from LP to HP or back, K1 stops at OFF for a moment (turned again after a
short pause, it goes on), so the track's own sound is easy to find. OFF, the filter is not run: the track's sound is
untouched, sample for sample. FILTER and RESONANCE can be locked on a step (section 5: a step held, then SEL). Saved
with the settings (SAVE); settings from before 0.52 have every track's filter OFF. In USB audio each track's own input
has its filter.

### SIDECHAIN and SC TIME

Choose the track to turn down with SELECT. Press SEL four times from HOME. For a bass line
that dips with each kick, select D1 as its source. Each piston moves down as gain falls.
The label below it shows the source on SIDECHAIN and the gain change in dB on SC TIME.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SIDECHAIN | SOURCE — OFF, S1–S4, D1–D4 | DEPTH 0–100% | THRESH −60 to 0 dB | RELEASE |
| SC TIME | ATTACK 1–100 ms | RELEASE 10–1000 ms | RATIO 1:1 to 20:1 | DEPTH |

Try DEPTH 90%, THRESH −36 dB, ATTACK 3 ms, RELEASE 160 ms and RATIO 6:1.
Select the same track as its own source for ordinary compression. Detection follows VOL
and FILTER, before compression. Gain reduction affects the mix, sends and individual USB stem.
OFF, zero depth or 1:1 bypasses compression. SEL after SC TIME returns to the previous page.
SAVE stores all eight compressors in the pattern. Older patterns load with SOURCE off.
Back up before downgrading. Firmware 0.67 cannot read patterns saved by 0.68.

![SIDECHAIN](img/sidechain.png)
![SC TIME](img/pressure.png)

### GLO (GLO)

![The GLO page: its tabs GLO, MIDI, USB, BT, LINK and on, GLO filled; the voices of S1..S4 and those free, S1's VOICES MONO, VELOCITY ON, METRONOME REC, QUANTIZE ON; under them ID and VER, the package's identity and the firmware's version](img/screen-glo.png "The GLO page")

The firmware and its global settings:

| Knob | Setting | Values |
| --- | --- | --- |
| K1 | VOICES | The selected synth track's: OFF, MONO (each track's at first), 2, 3, 4; four in all, never another's last (section 8). A drum track's: DRUM, its own |
| K2 | VELOCITY | ON (right: the keys play as they land), OFF (left: at a fixed 100) |
| K3 | METRONOME | OFF (left); REC (middle: a click on each quarter note while recording live, the bar's first higher and louder); COUNT (right: REC, and a bar's count-in when recording starts from a stop) |
| K4 | QUANTIZE | ON (right, as it comes: a note recorded live goes to the nearest step), OFF (left: it stays where you played it; section 5) |

Above the knobs, how the four voices are shared out: S1..S4 each its number (OFF in red, the selected track's
lit) and FREE, those no track has. Under them, the package's identity (the installer's) and the firmware's version.
Section 8 has more on VOICES and VELOCITY, section 5 on the metronome and QUANTIZE.

### MIDI (GLO again)

![GLO's MIDI page, MIDI filled in the tabs: every track's channel above the knobs (S1 on 1, S4 OFF, D1 on 10), S1's CHANNEL 1, IN CHANNELS, CLOCK IN+OUT; under them what IN does](img/screen-midi.png "The MIDI page")

GLO again opens MIDI, how Terykons talks to other gear (section 10):

| Knob | Setting | Values |
| --- | --- | --- |
| K1 | CHANNEL | The selected track's MIDI channel (SELECT picks the track): OFF (left), 1 to 16. At first S1 to S4 on 1 to 4, D1 to D4 on 5 to 8. OFF: the track sends no MIDI (it still plays), and IN CHANNELS gives it none |
| K2 | IN | SELECTED (left, as it comes): a note in on any channel plays the selected track. CHANNELS (right): a note in on a track's channel plays that track (on several, all of them); on a channel no track has, the selected one |
| K3 | CLOCK | OFF, IN, OUT, IN+OUT (right, as it comes): whether the clock (with Start, Continue and Stop) is followed from MIDI in, sent out while the song plays by its own tempo, both, or neither |

Above the knobs every track with its channel (the selected one lit, OFF a red dash); under them what IN does just
now. A note out keeps its channel: the note-off goes where its note-on went, the channel changed meanwhile or not; a
note in held goes to the tracks it started on, IN or the selected track changed meanwhile or not. CLOCK OUT turned
off while the song plays by its own tempo sends a Stop; CLOCK IN turned off while it follows a clock stops it. All
three are saved with the settings (SAVE); settings from before 0.39 have them as they come.

### USB (GLO again)

![GLO's USB page: the computer's inputs, 3 to 10 each with its track's name, S1 lit, and 1-2 the mix](img/screen-usb.png "The USB page")

GLO again opens USB: what the computer gets over the cable (section 10), the mix on its inputs 1-2 and each track on
an input of its own, S1 to S4 on 3 to 6, D1 to D4 on 7 to 10 (the selected track lit). The page has no knob: the FM-1
is always these ten channels. A Mac sees one device, Terykons FM-1 with 10 inputs and 2 outputs.

### BT (GLO again)

![GLO's BT page, BT filled in the tabs: BLUETOOTH MIDI ON, WAITING; the NAME a computer or a phone finds the FM-1 by, Terykons and four characters; under it what to do next, and that SAVE keeps it](img/screen-bt.png "The BT page")

GLO again opens BT, Bluetooth MIDI (section 10): a computer or a phone plays the FM-1 without a cable, and gets its
notes and its clock. **K1** to the right turns it on, to the left off. It is off as it comes, and SAVE keeps it for
the next start, with the settings. Beside ON, the link in a word; under the NAME, what to do next:

| Shown | What it means |
| --- | --- |
| OFF | The radio is off: nothing is sent, nothing can connect |
| ON, STARTING | The radio is starting: a moment |
| ON, WAITING | The FM-1 can be found: pick it among the computer's or the phone's Bluetooth MIDI devices by its NAME, Terykons and four characters, 0 to 9 and A to F (this FM-1's own: Terykons 1A9F, say) |
| ON, CONNECTING | A computer or a phone has linked and is opening MIDI |
| ON, CONNECTED | MIDI goes both ways, as over USB |
| ON, FAILED | The radio did not start: K1 left and right, or switch the FM-1 off and on |

BLUETOOTH CONNECTED and BLUETOOTH DISCONNECTED are said as the link comes and goes. One computer or phone at a
time. The page has one knob, K1.

### BT AUDIO (GLO again)

![GLO's BT AUDIO page, BT AUDIO filled in the tabs: ON, PLAYS; a list of the headphones, marked PLAYS, a speaker, marked NEW, and SEARCH; under it that the sound is 0.15 to 0.3 s late and the FM-1 itself silent](img/screen-bt-audio.png "The BT AUDIO page")

GLO again opens BT AUDIO: the whole mix to Bluetooth headphones or a speaker. It comes 0.15 to 0.3 s late, so it is to
listen by, not to play the keys by. It has nothing to do with the page BT, whose MIDI can stay off.

| Knob | Setting | What it does |
| --- | --- | --- |
| K1 | ON | Right: on. It calls the last device at once, or searches when none is remembered. Left: off, and the FM-1's own speaker is back |
| K2 | PICK | The remembered devices (KNOWN), those the search has found (NEW), then SEARCH |
| K3 | CONNECT | Right: connects the one picked, or searches. Left: disconnects; on a remembered one that is not connected, left twice forgets it |

**The first time:** put the headphones in pairing mode, K1 to the right, wait for the list, K2 to yours, K3 to the right:
CONNECTING, then PLAYS. The FM-1 remembers four devices and shows up to eight it has found.

While it plays, the FM-1's own speaker and headphone jack are silent; the volume is MASTER's, and the computer's sound
(USB) goes to the headphones too. It is off again after every power-on. It takes about a tenth of the processor, and lends the end of
ECHO's line: the line holds 0.8 s meanwhile (a 1/2 is halved under 146 BPM, not 108), and until the FM-1 is switched off
a little less than before (under 114).

| Shown | What to do |
| --- | --- |
| NONE FOUND | Pairing mode again, then K3 to the right |
| NO ANSWER | They are off, or a phone has them: disconnect them there, K3 to the right |
| REFUSED | Forget them (K3 left, twice), then search anew |
| DISCONNECTED | Switched off or too far: K3 to the right calls them back |
| (one earbud of two is silent) | Some earbuds may do this, the Sony WF-1000XM4 for one: reported on another firmware with the same Bluetooth code, no fix yet. Put the silent one in its case, or take other headphones |

Tried with one pair, Redmi Buds 6 Active.

### LINK (GLO again)

![GLO's LINK page, LINK filled in the tabs: ON, ALONE; USB CABLE, CONNECTED and the FM-1's address; under it what to switch on in Live](img/screen-link.png "The LINK page")

GLO again opens LINK, **Ableton Link**: the FM-1, Ableton Live, music apps and other FM-1s share one tempo and one beat,
and start and stop together. There is no master and nothing to set up between them: whoever turns the tempo turns it for
all.

| Knob | Setting | Values |
| --- | --- | --- |
| K1 | LINK | OFF (left, as it comes), ON |
| K2 | OVER | What the FM-1 reaches the others over: USB CABLE (as it comes), WI-FI (your router's), OWN WI-FI (the FM-1's own network) |

What the knobs were left at is done half a second later. Beside ON, the page says CONNECTING, then ALONE or how many
others there are (1 PEER, 2 PEERS; it counts up to eight), and AT THE BAR or PLAYING. Both settings are kept by themselves when the FM-1 is
stopped, or with SAVE.

**With a computer, over the cable (USB CABLE).** Turn K1 to ON: the computer sees a network adapter beside the FM-1's
sound and MIDI. USB comes back anew for it, about a second, so turn LINK on before you record. The first link takes 10
to 20 seconds: the computer gives the adapter an address. On a Mac nothing has to be installed; other computers are not
tested yet. In Ableton Live: Preferences, Link Tempo MIDI: Show Link Toggle on, Start Stop Sync on; then press **Link** at
the top left. If the computer's firewall asks about Live, allow it.

**Over your Wi-Fi (WI-FI).** The FM-1 has no letters to type a password with, so it gets the network from the computer
once: connect it by USB, open the site's [Wi-Fi page](https://gravkode.github.io/gravkode-fm1/wifi/) in Chrome or Edge, pick
the network and type its password there. From then on it joins by itself. It hears 2.4 GHz networks only. The FM-1 keeps
up to four networks, and a key made from each password, not the password.

**Without a router (OWN WI-FI).** The FM-1 makes a network of its own, FM1- and four characters; its name and password are on
the page. Join it from the phone or the computer, and switch Link on in the app. This network has no Internet, and room for four
devices.

With LINK on:

- **PLAY** alone starts at once. With others in the session it waits for the next bar (PLAY AT THE BAR) and starts them
  too; PLAY again before the bar calls it off. When another starts, the FM-1 comes in at the same bar. STOP stops
  everyone. An app whose start and stop sync is off shares the tempo and the beat only.
- **The tempo:** TEMPO on the FM-1 turns everyone's, by whole BPM. A session at 125.5 plays at 125.5 here too; the screen
  shows 126. The FM-1 takes the tempo of a session it joins. A pattern with a TEMPO of its own (PATTERN) sets everyone's as
  it comes in; the next one without brings the song's back.
- **MIDI clock:** one coming in is not followed while LINK leads; the clock going out goes on, in time with the session.
- **The network lost:** the FM-1 plays on at the tempo it had, and joins again when the network is back.

### SCREEN (GLO again)

GLO again opens **SCREEN**: K1 THEME picks the screen's colours, at once, from eleven palettes: AMBER MONO (as it
comes), TEAL, AMBER, CYAN, ICE, GREEN, LIME, VIOLET, PINK, RED and MONO, each shown under the knobs as a swatch of its
two colours, the one shown framed. **AMBER MONO** turns the whole screen into shades of one amber, an old terminal's:
HOME's scene, the icons, REC and the tracks' colours too, each by its brightness (its swatch: three steps of the ramp;
while it is on, the other swatches show in amber too). In the other ten only the theme's two brightest colours change
(values, the knob turned, the selected track, the steps and notes); the greys stay, REC stays red. Settings saved with
a theme chosen keep it; settings whose THEME was never turned come up in AMBER MONO. The pictures in this manual are
in TEAL, each track in its colour. K2 SKY picks the sky over HOME, LIVE and the effect's lake: DAY (a blue sky
paling to the horizon, a sun flaring at each kick, soft clouds drifting slowly at the tempo's pace) or NIGHT (as it
comes: a deep blue sky, a moon, stars twinkling at each hi-hat); settings saved with SKY OFF (before 0.46) come up
NIGHT. Both are saved with the settings (SAVE). The splash at power-on (the logo) keeps its own colours: it is drawn before the
settings are read.

![GLO's SCREEN page: THEME at TEAL, SKY at NIGHT, the eleven palettes' swatches under them, AMBER MONO's first, TEAL framed](img/screen-theme.png "The SCREEN page")

### DEMOS (GLO again)

![DEMOS](img/screen-demos.png)

Six styles, a demo and a song of each. A demo is a pattern with everything its own: sounds, mixer, HALL and ECHO, MASTER,
tempo. A song is a whole track of about three to four minutes, six to eight patterns in the SONG page's rows; the demo is its main
pattern, so a song adds five to seven more. These are the demos' patterns on a new FM-1:

| Pattern | Demo |
| --- | --- |
| 1 | TECHNO |
| 2 | AMBIENT |
| 3 | ELECTRO |
| 4 | HARD TECHNO |
| 5 | ACID TECHNO |
| 6 | DUB TECHNO |

They are ordinary patterns: play them, change them, clear them. The page shows by each demo where it is: IN and its pattern
where it is as it came, untouched; OLD IN for one of an earlier Terykons, untouched; INTO and the pattern K1 would put it into;
NO ROOM when no pattern is empty. A bar at the left marks what K2 has picked: all the demos, or the style whose song it is. The last
line says what K1 would load, ALL DEMOS or ITS SONG, and how many patterns that puts in or how many more must be empty.

**K2, PICK,** chooses what K1 loads: ALL DEMOS, as the page opens, then TECHNO SONG to DUB TECHNO SONG.

**K1, LOAD,** with the demos picked, puts those missing into the empty patterns, one after another, the sound going on: DEMOS
LOADING, then DEMOS IN and where each one is. A saved pattern is always protected, even with only locks or hidden steps. The FM-1 also
skips the queued pattern and the playing pattern if it has unsaved changes. A demo there already, untouched, is not put in
twice. No empty pattern left: DEMOS NO EMPTY PATTERN. Fewer empty patterns than demos missing: those that fit go in, DEMOS
NO ROOM FOR ALL. Playing, with the flash's spare room used up: DEMOS STOP TO LOAD (stopped, room is made). DEMOS NOT HERE:
INSTALL AGAIN: the update was cut off before it wrote the factory music; install the same version once more. SOUNDS NOT HERE:
INSTALL AGAIN, at power-on: the same, for the factory sounds, HOME's pictures, 6-OP FM's banks or SPEECH's words.

With a song picked, **K1** puts its patterns into empty ones and its rows into the SONG page. SONG LOADING, then SONG IN: SEE
HOME, SONG: press HOME until SONG, then PLAY. It never writes over a song: with rows there it says SONG NOT EMPTY: CLEAR IT
(hold OCT- on SONG); with too few empty patterns, SONG NEEDS 3 MORE EMPTY, say, and nothing goes in. HOME + SEQ on the SONG
page takes the song's rows out again (UNDO SONG), for another one; its patterns stay.

**K3, UPDATE,** replaces a demo of an earlier Terykons by the present one, in the same pattern. Only a demo that is still
exactly as it came, OLD IN on the page, is replaced; one that you changed, or that the song or the chain plays, is left alone.
It works with the sequencer stopped (DEMOS STOP TO UPDATE); with nothing to replace it says DEMOS NOTHING TO UPDATE. DUB TECHNO
has no earlier one: K1 loads it. An update of the firmware does none of this by itself.

Putting demos or a song in forgets HOME + SEQ's undo of the pattern: its memory holds each pattern as it is written. Your own patterns play
with the song's sounds, effect and tempo, which a demo leaves as they were: on a new FM-1 120 BPM, HALL and ECHO off.

GLO once more opens DEBUG, the two cores' timings (section 11).

### HALL, TAPE, ECHO, MASTER (FX)

![MASTER](img/screen-master.png)

The first three pages show the lake. The fourth FX page is **MASTER** (not the MASTER knob on the panel, which is the volume, after everything else). The whole mix goes through MASTER, then GLUE, then EQ, then GAIN, then LIVE's effects and its filter. K1 DRIVE takes the stereo mix from soft saturation into heavy distortion above 65. K2 WARMTH softens the highs. K3 MIX blends in the processed sound. K4 GAIN lifts the finished mix by up to 12 dB, clean, into the limiter; at 0 DB it does nothing. Like a track's DRIVE, its curve works at twice the sound's rate, so high notes stay clean. Zero DRIVE or MIX bypasses it. SAVE keeps these controls across patterns. Processing follows HALL and ECHO on the stereo output and USB 1–2. USB 3–10 stay dry. The miner’s expression follows DRIVE.

### GLUE, EQ (FX)

![The GLUE page: the gauge's needle at 3.2 DB, beside it the seam pressed between two layers of rock; GLUE 60, ATTACK 10 MS, RELEASE AUTO, MIX 100%](img/screen-glue.png "GLUE")
![The EQ page: the curve over the frequencies, a dot on it for each band; LOW +3.5 DB, MID -4 DB, HIGH +3 DB, MID FREQ 680 HZ](img/screen-eq.png "EQ")

FX's last two pages finish the whole mix, after MASTER. Like MASTER they belong to the song, and SAVE keeps them. You hear them on
the FM-1 and on USB 1–2; USB 3–10 stay dry. With GLUE at OFF and the bands at 0 DB the sound passes untouched.

**GLUE** is a compressor on the whole mix. It holds the loud moments down, so drums, bass and synths move as one.

| Knob | Parameter | What it does |
| --- | --- | --- |
| K1 | GLUE | How hard it holds: OFF, then 1 to 100. The loudness stays about the same |
| K2 | ATTACK | How soon it takes hold, 0.1 to 30 MS. Longer lets the hits through, shorter rounds them off |
| K3 | RELEASE | How soon it lets go, 0.1 to 1.2 S. AUTO, at the right end, follows the music: quick after a hit, slow after a loud passage |
| K4 | MIX | How much of the held sound you hear. At 50% the hits come through whole over a dense sound |

The gauge shows how many decibels it takes off now, and the coal seam beside it is squeezed as much. Start with 2 to 4
DB on the loudest hits. Inside, turning GLUE up lowers its threshold from about -11 to -26 dB and raises its ratio from 2:1 to
3:1, with a soft knee of 10 dB. The lowest bass counts for less, so a kick does not pull the rest down with it.

**EQ** has three bands, each from -12 to +12 DB, half a decibel a step. Turning past 0 DB, a band stops there for a moment.

| Knob | Parameter | What it does |
| --- | --- | --- |
| K1 | LOW | Everything below about 120 HZ: the kick and the bass |
| K2 | MID | A wide band around MID FREQ |
| K3 | HIGH | Everything above about 7 KHZ: the hats and the air |
| K4 | MID FREQ | Where MID is, 200 HZ to 5 KHZ |

The curve shows what the bands do together, low notes on the left. These two pages have no parameter locks and no MIDI
CC, and LIVE's knobs leave them alone.

### ARP (ARP)

![The ARP page, ARP filled in its tabs (ARP, ARP 2, RANDOM, EUCLID, KEYS), S1 CHORDS under them: S1's arp, UP-DOWN over two octaves, C E G held; its ladder from C4 up to G5 and back, the note playing white with a line down from it; MODE UP-DOWN, RATE 1/16, OCTAVES 2, small, in the bottom band; S1 HELD 3](img/screen-arp.png "ARP")
![The ladder as the arp plays, in the simulator](img/arp-ladder.gif "ARP playing")

The selected synth track's arpeggiator: the notes held (the keys, MIDI in, and the track's own steps) played one after
another, in time. ARP shows its page, ARP again its second, then RANDOM, EUCLID and KEYS (below); with ARP held, SELECT turns to any. ARP is half lit
while the selected track's arp is on. The knobs are small, in the bottom band; under them the track and the notes its
arp holds (HOLD while it keeps them).

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| ARP | MODE | RATE | OCTAVES | GATE |
| ARP 2 | GATE | HOLD | — | RATE |
| RANDOM | NOTES (a drum track: HITS) | VELOCITY | SOUND | ROLL |
| EUCLID | HITS | STEPS | ROTATE | ACCENT |
| KEYS (a synth track) | ROOT | SCALE | CHORD | VOICES |

- **MODE:** OFF; UP, low to high; DOWN; UP-DOWN, up and back, the ends once; RANDOM (not the same note twice running,
  while there is another); AS PLAYED, in the order the keys went down; CHORD, all its notes together each time.
- **RATE:** a note value at the tempo, as ECHO's: 1/32 to 1/2, triplets (T) and dotted (.). A 16th as it comes.
- **OCTAVES:** 1 to 4: the notes, then again an octave up, and so on.
- **GATE:** each note's length, 5 to 100 % of RATE (50 as it comes); at 100 % they run into one another.
- **HOLD:** the notes go on once the keys are let go, until the next keys come.

The page draws the arp as a ladder: its notes across in the order it plays them (CHORD: a column an octave, its notes
stacked), each as high as its pitch, in the track's colour, the note playing white. With nothing held it shows a
chord's shape (the last one played, or C major), dim.

**In time.** While the song plays, the arp's notes fall on the song's grid: 24 ticks a quarter note, as MIDI clock
(a MIDI clock in's too); keys played between wait for the next of RATE's. Stopped, the first note sounds at once and
the rest follow at the tempo.

**What it plays.** The keys and MIDI in on the selected track, and the track's steps: a chord on a step is held for
the step's length and played through the arp (record a chord, the arp plays it). Recording records the keys, not the
arp's notes. The arp's notes go out over MIDI on the track's channel, as the sequencer's do; the keys' own notes do
not while it is on.

**Saved with the sound.** The arp is part of the track's sound: SAVE keeps it, a user preset holds it, and ALGO keeps
it when it changes the engine; a factory preset, and a sound saved before 0.34, has it OFF. A drum track has none.

### RANDOM (ARP a third time)

![RANDOM on S2: its notes across, the varied ones in the track's colour, where they were dim behind them; under them their velocities as bars, and a mark at each step with locks; NOTES 50%, VELOCITY 60%, SOUND 30%, ROLL 1; HOME + SEQ: UNDO in the bottom band](img/screen-random.png "RANDOM")

Varies the selected track's steps by chance, starting from what is there. Each knob says how much, 0 to 100 %, and
turning it back to 0 gives the steps back exactly as they were. It works stopped or playing; you hear every turn.

- **K1 NOTES** (a synth track): that share of the steps take the notes of another step of the track, some an octave
  up or down. The rhythm stays, and so do the notes you chose.
- **K1 HITS** (a drum track): soft hits on empty steps, up to about two in five of them. The hits already there stay.
- **K2 VELOCITY:** each step harder or softer, by up to 64 at 100 %.
- **K3 SOUND:** each step gets its own TIMBRE, MORPH and CUTOFF (a drum: TONE and DECAY), up to 50 away from where
  they were. They are locks like any other, so they show under the steps and can be turned or cleared one by one.
- **K4 ROLL:** another throw with the same amounts, 1 to 99. Turned back, it is the throw you had.

HOME + SEQ undoes everything RANDOM did to the track. The result is ordinary steps: edit them, copy them, save the
pattern. Changing anything else in the pattern keeps the result and starts the amounts at 0 again, from the steps as
they now are; so does choosing another track.

### EUCLID (ARP a fourth time)

![EUCLID on S2: the round as a ring, 7 of its 16 steps big, 7/16 in the middle; under it the track's steps as bars, the hits and where the steps were; HITS 7, STEPS 16, ROTATE 0, ACCENT 40%; HOME + SEQ: UNDO in the bottom band](img/screen-euclid.png "EUCLID")

Makes the selected track's rhythm: a number of hits spread as evenly as they go over a number of steps. 4 over 16 is a
kick on every beat, 3 over 8 the tresillo (x..x..x.). It works stopped or playing, on an empty track too.

- **K1 HITS:** how many, from 0 to STEPS. At 0 the track is as it was before.
- **K2 STEPS:** the round they are spread over, from 1 to the track's LENGTH. It starts at 16, or at LENGTH if that is
  shorter. The round repeats up to the track's end. For a round of 7 that drifts against the other tracks, set the
  track's LENGTH to 7.
- **K3 ROTATE:** the whole round starts that many steps later.
- **K4 ACCENT:** the first hit of each round keeps its velocity, the others play softer, at 100 % about a fifth of it.

A synth track keeps its notes: each hit takes those of the next step the track had, in their order. A track with no
steps takes the chord played last, a drum its own sound. A hit on a step that was on keeps that step's locks; a step
that goes silent loses them.

The ring shows the round from the top, clockwise: the hits big, the step playing white. Under it are the track's steps,
as high as they are loud.

HOME + SEQ undoes everything EUCLID did to the track. The result is ordinary steps, as RANDOM's. Each of the two pages
starts from the steps as they now are: make the rhythm here, then vary it on RANDOM.

### KEYS (ARP a fifth time)

![KEYS on S2: the keyboard, its white keys named A to G and on, the A's in the track's colour, the fourth one held and white; above it the notes it plays, D4 F4 A4; ROOT A, SCALE MINOR, CHORD TRIAD, VOICES 3; WHITE KEYS: THE SCALE in the bottom band](img/screen-keys.png "KEYS")

What the keys play on a synth track: a scale in place of all the notes, a chord in place of one. From ARP it is one OCT-
away. A drum track has no KEYS.

- **K1 ROOT:** the scale's first note, C to B.
- **K2 SCALE:** OFF, MAJOR, MINOR, DORIAN, PHRYGIAN, LYDIAN, MIXOLYD, HARM MIN, MAJ PENTA, MIN PENTA, BLUES. The white
  keys play it in order from ROOT, C3 to B3 at OCT +0; in a scale of seven notes the eighth key is the first an octave
  up. ROOT's keys are half lit. The black keys are silent (MINOR WHITE KEYS ONLY). One scale for S1 to S4.
- **K3 CHORD:** what one key plays, each synth track its own: OFF, TRIAD, 7TH, 9TH, 6TH, SUS4, POWER, MINOR, MINOR 7,
  MINOR 9. TRIAD to SUS4 are built from the scale's notes, major or minor as they fall; with SCALE OFF, from a major
  scale on the note. The last four have one shape on any note.
- **K4 VOICES:** the track's, as on GLO.

**Voices.** CHORDS, STRING MCH and CHIPTUNE play the chord on one voice, as the nearest of their own eleven (section 6):
they have no diminished chord and no major one with a minor seventh. Any other engine takes a voice a note. With too few
the screen says so (CHORD TRIAD, VOICES MONO): 7TH on three voices leaves out its fifth, any other chord its last notes.
The arp takes all of a chord's notes, whatever VOICES.

**Steps.** A step takes what was heard, put on by hand or recorded: the chord's notes, or on those three engines the note
and its chord as a lock on K3. A step held, K1 NOTE goes along the scale and builds the chord on each note. EUCLID's new
hits take the chord too. Changing ROOT, SCALE or CHORD changes no step already there.

**MIDI.** Notes coming in play as they are, with no scale and no chord. The keys' chord goes out note by note; from those
three engines, its first note only.

ROOT, SCALE and CHORD are kept with the settings, across a restart; they belong to no pattern and no preset. On LIVE the
keys are mutes, solos and effects, and play no notes.

---

## 5. The sequencer

![HOME playing at night: the mine behind (the chimney, the small headframe, the big one with its two red sheaves, the winding house with its windows lit), a yellow ribbon of light across the sky, the moon; S1 (rose, at the left, selected: a marker and its name over its top) and S2 (orange) in front, D1 (green) and D3 (blue) behind; S1's level at the bottom right; S1, CHORDS below](img/screen-seq.png "HOME: the terricons and the mine")

![Step mode (SEQ) playing: the eight tracks' 16 steps a row each, S1 to S4 then D1 to D4, each in its track's colour, S1's row on a rose ground; each track's step playing lit, its notes flashing; a notch marks a chord; the four pages; STEP in the bottom band](img/screen-seq-steps.png "Step mode: every track")

![One bar playing, in the simulator: HOME's terricons at the left, step mode's eight tracks at the right](img/seq-playing.gif "SEQ playing")

![SELECT turned: the eight tracks in a row, S2 filled; under them S2 large, its icon, MONO at the right, its engine VA VCF, its preset INIT, its 16 steps](img/screen-tracks.png "The track's card")

Eight tracks play together. The four synth tracks, S1 to S4, each have their own engine, OSC knobs and voices
(sections 6 and 8). The four drum tracks, D1 to D4, each play a drum of Plaits' (a kick, a snare or a hi-hat, in two
models each) with four pages of knobs of their own (section 4), in a voice of their own: they never take the synth tracks'
four. Every track has its own steps, LENGTH and SWING, all at one TEMPO, through the one effect; each synth track
has its own envelope and LFO (a drum decays on its own, by its DECAY). SELECT picks the track the page, the keys and
step mode are for; the keys play along with the sequencer. A track has 64 steps in four pages of 16, as many as its
LENGTH (1 to 64): tracks of different lengths drift against each other and meet again (a polymeter). A step holds a
note or a chord of up to four, its velocity and its length.

A fresh FM-1's tracks are a lead (WAVESHAPE), a bass (VA VCF), chords (CHORDS) and a pluck (STRING), one voice each,
and a kit: a kick (D1), a snare (D2), a closed hi-hat (D3) and an open one (D4), the hats bright and clean (TONE 85,
CLEAN 100).

### HOME: the terricons and the mine

HOME opens on the song at a glance: a Donbas mining town's skyline, its terricons a track each. They stand in two rows
on a plain: the four drum tracks behind (D1 to D4, left to right, smaller, in the haze), the four synth tracks in
front (S1 to S4, bigger), each in a colour of its own (rose, orange, amber, yellow for S1 to S4; green, teal, blue,
violet for D1 to D4). They are spoil heaps as the Donbas has them: rocky, flat-topped, gullies running down them,
each its own height and shape; in each row the tallest stands behind the others.

![HOME by day, in the simulator: a blue sky, the sun, clouds drifting, the mine behind the terricons, smoke from the chimney](img/home-day.gif "HOME by day")
![HOME at night, in the simulator: the moon, the stars, a ribbon of light waving, the sheaves turning, the winding house's windows lit](img/home-night.gif "HOME at night")

- **The mine** stands behind them: a headframe whose two sheaves turn while the song plays (an eighth of a turn a
  beat; still when it stops), a smaller headframe and a gallery running up to the big one, a chimney smoking by day,
  and the winding house, whose windows light up at night a few at a time, others every few seconds.
- **The sky** (GLO's SCREEN, K2 SKY): by NIGHT, as it comes, a deep blue sky, the moon, stars twinkling at each
  hi-hat, now and then a shooting star, and a yellow ribbon of light across it, waving with the synth tracks'
  sound; the horizon glows rose and flares at each kick. By DAY a blue sky paling to the horizon, the sun flaring at
  each kick, soft clouds drifting at the tempo's pace, the plain green and brown. With a sky the page moves on its
  own, about 20 times a second while all is quiet.
- **A track with no step on** in the pattern has no terricon; its place stays empty, so every one keeps its place.
- **A quiet track's terricon** rests, its rim in its colour. **A sounding one** grows taller as it sounds and sinks
  back as it fades, its rim brighter the louder (its own sound, measured before the mix; a drum's hit swells it).
- **A muted track's terricon** (or one silenced by another's solo, the mixer) is grey and still.
- **The selected track's terricon** has a thicker rim, a marker and its name over its top; its level, six segments
  in its colour, is at the right of the bottom band, under CPU, their edges in line.
- **The scene** goes on under the page, 28 rows more, down to a bottom band half as high as other pages' (32
  pixels), its sound's name smaller. SELECT picks another track.
- **The bottom band:** the track (S3) and its engine, MUTE / SOLO, CPU; its sound's name (a * once changed after its
  preset). A moment's message (TEMPO 120, PATTERN ...) takes its place, and while counting in IN 4 .. 1.
- **K1 TEMPO** (30 to 300 BPM, a step is a 16th; the song's), **K2 SWING** (the selected track's, 50 % straight to
  75 %; with SEQ held, the pattern's, every track's), **K3 LENGTH** (the selected track's: a step at a time up to 16, then 32 and 64; with SEQ held,
  the track doubled or halved), **K4 SPEED** (the selected track's step, as on TEMPO), HOME + K4 the pattern (Patterns, below); their values show in the bottom band as they turn.

The terricons redraw on their own while anything sounds, about 30 times a second, fewer once the sound takes over
55 % of the time (about 13 at 95 %). The scene's drawings (the headframes, the winding house) are in the brand book, docs/brand.

A list over the page (the tracks, the patterns, a preset's slots, the presets' browser) stops it until the list
goes.

### Step mode (SEQ)

SEQ turns step mode on (SEQ lit), from any page: the screen shows every track, the 16 white keys are the steps of
the page shown, and the keys no longer play. SEQ again shows the selected track alone (below), and a third time turns
step mode off and goes back to the page it was pressed on; HOME turns it off and shows HOME's terricons. Another
page's button (EDIT, LFO, ENV, SEL, FX, GLO, ARP) opens that page and step mode stays on: the white keys are still the
steps there, the black keys the tracks (but on SEL's pages the keys mute and solo, as ever), OCT- and OCT+ the pages of 16; a step held and a knob turned locks the knob
on it (Parameter locks, below). SEQ blinks while step mode is on another page, four squares in the header; SEQ there
goes back to the grid.

The screen then shows every track, as the keys do, under TEMPO, SWING and LENGTH (small knobs at the page's top; the
engine is in the header, the bottom band one line of state). There are eight rows, 15 pixels apart, on down to the
screen's foot: S1 to S4 then D1 to D4, named at the left, each in its track's colour (its terricon's on HOME), the
selected one on a ground of its colour. Across them run the 16 steps of the page shown (the white keys), in beats of
four. A step on is lit in its track's colour, brighter the harder it plays (the selected track's brightest); a notch
at its corner marks a chord, a mark at its foot its locks, a mark at its top MICRO (left of the middle sooner, right later), dark cuts RATCHET (one near its left edge: FLAM); past a track's LENGTH, a dot. Each track's step playing
lights (tracks of different lengths drift apart), a note flashing white as it begins. A held step is framed in white.
The pages are under the rows, as on HOME.

| Do | What happens |
| --- | --- |
| Tap a white key | Its step on (with the last note or chord you played: C4 before any; on a drum track, the drum's own note), or off. Held longer than 0.4 s, or with a knob turned, a step on stays on |
| Hold a white key, turn K1 | Its notes up or down, a semitone a detent; with a SCALE on (KEYS, section 4), a note of the scale |
| Hold a white key, turn K2 / K3 | Its VELOCITY / its DURATION, how many steps its notes last (1 to 64) |
| The first eight black keys | Track S1, S2, S3, S4, D1, D2, D3, D4 |
| OCT- / OCT+ | The page before / after |
| Hold a white key, then EDIT, turn K1 | MICRO: that step sooner or later (Parameter locks, below) |
| Hold a white key, then EDIT, turn K2 | RATCHET: FLAM, a soft hit just before it; or its notes repeated, 2, 3, 4, 6 or 8 times |
| Hold a white key, then EDIT, turn K3 / K4 | Its condition (as ALGO) / its SLIDE |
| Hold a white key, OCT- | That step copied (COPY STEP 3): its notes, locks, condition, SLIDE, MICRO, RATCHET and sound |
| Hold white keys, OCT+ | The step copied, pasted on each of them (PASTE 2 STEPS) |
| Hold SEQ, tap a white key | That step is the last: the LENGTH (on every page; step mode stays as it is) |

The keys' lights show the selected track's steps: a step on lit, an empty one mid, one past the LENGTH dim, the
step playing the other way round (an empty one lights, one on goes out); the black keys show the tracks: the
selected one lit, one with voices mid (a drum track always), one without dim, each flashing as it plays a note.

### The track alone (SEQ again)

![SEQ again on S1: its notes as a piano roll, the page's 16 steps across, the keyboard at the left with C4 and C5 named; a chord on step 3, E4 and D4 two steps long, G major on step 9; the step playing lighter; S1 NOTES in the bottom band](img/screen-seq-notes.png "The notes of a synth track")
![SEQ again on D1: its 32 steps, a page a row, page 2 (on the white keys) on a green ground, each step's velocity a bar, pages 3 and 4 past its length; D1 STEPS in the bottom band](img/screen-seq-drum.png "The steps of a drum track")

![One bar playing, in the simulator: S1's piano roll at the left, D1's pages at the right](img/seq-notes.gif "The track alone, playing")

SEQ pressed again in step mode shows the selected track alone, all of the screen its own, under the same knobs
(TEMPO, SWING, LENGTH); the bottom band names it, with NOTES or STEPS. The keys work as in step mode: a white key
puts its step on or off, held with K1 to K3 its notes, velocity and length; OCT- / OCT+ the pages; the black keys 1
to 8 another track (the view following it, notes or steps); SEQ held and a white key the LENGTH. SEQ a third time
goes back to the page step mode was entered from; HOME to the terricons.

- **A synth track (S1 to S4): its notes as a piano roll.** The page's 16 steps across, in beats of four, as the
  white keys; 20 semitones up, the black keys' rows darker, a keyboard at the left with each C named and a line
  under it. A note is a bar in the track's colour on its row, as long as its length in steps (a note held from the
  page before goes on into this one), brighter the harder it plays, its start lit; a chord, its notes one over the
  other. The roll follows the track's notes: it stays while they fit, and centres them when one goes out of it
  (more than 20 semitones apart: the page's notes); a note still out of it is a mark at the roll's top or foot.
  The step playing has its column lighter, its notes flashing as they begin; the step held is framed in white; past
  the LENGTH the columns are darker. The pages are under it, as in step mode.
- **A drum track (D1 to D4): all its steps.** Its 64 steps a page a row, 1 to 4 at the left, the page on the white
  keys on a ground of the track's colour. A step on is its colour, with its velocity as a bar up from its foot (the
  harder, the higher); the step playing lights, a note flashing white, a mark under it; past the LENGTH, a dot.

### Step recording (REC)

Stopped, REC starts step recording (PLAY red, REC blinking): the notes you play go into the steps one after the
other, from the first step of the page shown. A chord (keys held together, up to four) or a single note fills one
step, at its velocity. SELECT moves to another step (to leave one as it is). REC again ends it; PLAY goes on
recording, live.

### Live recording (REC while playing)

While the sequencer plays, REC records what you play into the selected track as it goes round (PLAY red, REC
lighting on each beat, a red dot in the header; HOME's terricons show it sounding). REC again stops recording and
the sequencer plays on; stopping (PLAY) ends it too. REC while stopped and then PLAY records from the first step
(with METRONOME at COUNT, after a bar of clicks: IN 4 .. IN 1 in the bottom band; nothing plays or records meanwhile
but a note in the last half step, which goes to the first).

- **Each note goes to the nearest step** (GLO's K4 QUANTIZE ON, as it comes): to the step playing if you played it in
  the first half of that step, or to the next one if in the second half. That next step does not play it again this
  time round: you have just heard it.
- **QUANTIZE OFF keeps your timing.** The note is still written on the nearest step, and how far from it you played
  becomes that step's MICRO (below), up to half a 16th sooner or later. The next time round it sounds where you played
  it. A chord takes its first note's timing. A track with a slower SPEED has longer steps: a note farther than half a
  16th from its step is moved to that half. With QUANTIZE back ON, a step you record over loses its MICRO and plays on
  the grid; the others stay as they are.
- **Its velocity** is the key's (or GLO's fixed one); **its length**, how long you hold the key, in steps (at least
  one). Notes played within 60 ms of each other make a chord on one step, up to four.
- **A step's first note replaces** what the step held; every other step stays as it was. Play over a loop to change
  some notes and keep the rest.
- **On a drum track** any key records the drum's hit.
- **MIDI in's notes** (a keyboard over USB, TRS or Bluetooth) are recorded the same way, with their own velocity and length.
- **Hold SEQ while recording to erase:** after 300 ms the selected track's steps are switched off as the sequencer
  passes them (ERASE in the bottom band), for as long as SEQ is held. Letting SEQ go then does not switch step mode.
- **Undo a take:** HOME held and SEQ brings the pattern back as it was before the take's first note (or lock), or
  before an erase; again, the take back (section 5, Patterns).
- **SEQ tapped while recording** changes nothing: recording goes on, and the bottom band says HOLD SEQ TO ERASE
  (stepping, REC ON REC TO STOP). REC ends it; recording live, PLAY too.
- SELECT picks the track as usual, so you can record one track, then the next, without stopping.

**The metronome:** GLO's K3 METRONOME at REC (as it comes) clicks on each quarter note while recording live, the
bar's first higher and louder; at COUNT it also counts a bar in when recording starts from a stop (REC, then PLAY;
not while following a MIDI clock); at OFF it stays silent. The click is mixed after the effect, at MASTER's volume.
It is saved with the settings.

**Clearing a track:** hold SEQ and press REC. The selected track's steps go off and its automation (its locks, ALL
locks too) goes with them, at once, playing or stopped; its LENGTH, SWING and SPEED stay. Keep REC down for a second, a
bar on the screen filling, and its sound goes too: engine, knobs, filter, envelope and LFO as on a new FM-1 (S2: VA VCF,
preset INIT), LENGTH 16, SPEED 1/16, no CHORD, one voice. Its place in the mixer stays. The screen ticks what is gone:
STEPS, AUTOMATION, SOUND. SEQ let go then does not switch step mode.

![SEQ held and REC pressed: S1 CLEAR; STEPS and AUTOMATION ticked, SOUND not yet, HOLD REC beside it; the bar half full; UNDO: HOME + SEQ](img/screen-clear.png "Clearing a track")

**Clearing a pattern:** hold HOME and press REC: the same for all eight tracks of the pattern playing. REC kept down:
the eight sounds and the mixer (VOL, SEND, PAN, FILTER, WIDTH, mutes and solos) as on a new FM-1 too. The sounds belong to the
song, so the other patterns play the new ones as well, unless this pattern has its own (section 4, PATTERN): then only
its own change.

HOME + SEQ brings back everything a clear took, the sound included; again, it is cleared again. Another pattern picked
since: the steps stay gone, the song's sound still comes back (UNDO S2 SOUND).

### Parameter locks

![Step mode on the OSC page, four squares in the header; CHORDS' tabs, OSC first: S1's step 3 held, INVERSION 35 and CHORD 97 locked on it (in the theme's colour, marked), WAVE the track's own 50; in the bottom band the 16 steps on the white keys, the notes in S1's colour, steps 3, 6 and 7 marked as locked, step 3 held; STEP; STEP 3 LOCKS 2](img/screen-lock.png "Locks")

A step can have its own value of a track's knobs: a parameter lock. It holds from the step until the track's next step
that plays: a step that plays without locks brings the track's own knobs back. A step that locks without a note
(below) changes only what it locks and keeps the rest. Stopping brings the track's own knobs back once its sound has
died away.

- **Where:** in step mode, on the knob's page: SEQ, then EDIT, LFO or ENV (the mixer's: below; step mode stays on, SEQ blinking,
  four squares in the header). The white keys are the selected track's steps there (OCT- and OCT+ the other pages
  of 16; with a step held, they copy and paste it, below), the black keys the tracks. A step locked or held is lit, one with a note half lit. The bottom band shows
  the 16 steps (a note in the track's colour, a lock marked white) and STEP. EDIT held says where the locks are, in
  its hint.
- **A tap, a hold:** a tap on a step's white key puts it on or off, as on the grid. Held, the step is shown (STEP 3
  LOCKS 2 CHORD, and OFF for a step that is off), its locks heard and on the page; let go after 0.4 s or after a knob
  turned, it stays as it was.
- **A lock:** hold a step (or several) and turn a knob: each held step locks it, from its own lock or the track's
  value. While held, the step's locks are heard and the page shows them: a locked knob's name and value in the theme's
  colour, marked. Let go, the knobs show the track's own again. On the grid the knobs are still the step's notes,
  VELOCITY and DURATION.
- **What can lock:** OSC's three knobs; a synth track's ENV (ATTACK, DECAY, RELEASE), ENV 2 (SUSTAIN, CURVE, RANGE) and
  MOD's LFO RATE and LFO DEPTH; its FILTER, CUTOFF, RESONANCE and TYPE, and FLT MOD's ENV AMT, KEY TRACK and VEL; a drum
  track's DRUM page (TUNE and its two knobs), SHAPE and CLICK (CLICK, COLOR, BODY, CLEAN); the mixer's VOL and SEND
  (SEND locked on a step throws it into the effect), PAN (not WIDTH), FILTER and RESONANCE. K4 locks wherever it stands for one of
  these: OUTPUT's K4 is CUTOFF (a drum's CLICK), so it locks there too. Elsewhere (LFO DEST, the effect, the
  arp, GLO, the sound's other pages and knobs) the screen says LOCK NOT ON THIS PAGE: those are not locked.
- **The mixer's:** its keys mute and solo in step mode too, so hold the step on another page and press SEL (again
  for PAN, again for FILTER) with it held: its locks show on the selected track's strip and the knobs lock it (LOCK
  PAN L20, LOCK FILTER LP 4.6K). Let go, the strip shows the track's own.
- **A step's own sound:** hold a step (or several) and turn PRESET: the presets' browser opens for the step (STEP 3
  at its foot, STEP 3 +2 with three held), on the kind of the step's sound, OWN SOUND first and then the sounds of that
  kind; OCT- and OCT+ another kind; each chosen is the step's at once, heard while it is held. The step then plays that
  sound, another engine's too, until the track's next step that plays or locks, as a lock does; its other locks
  apply over it. OWN SOUND takes it off, HOME held and SEQ puts the steps' sounds back as they were when the browser opened;
  letting the steps go closes it. The track's own sound, its knobs, its preset and SAVE are untouched; VOL, SEND,
  PAN and the arp stay the track's. Up to 16 different sounds in a pattern (a 17th: 16 SOUNDS A PATTERN), each
  a lock of its step; a sound saved again in its user slot plays as saved. Playing, the pattern queued has its sounds
  ready too, from its first step.
- **The step's sound's knobs:** while a step with a sound of its own is held, the sound pages show that sound: its
  engine in the header (lit) and under the tabs, its pages as the tabs, its knobs' names and values, its icon, STEP
  and its name in the bottom band instead of PRESET. A knob that can lock locks from the sound's value; the others
  only show it (LOCK NOT ON THIS PAGE). EDIT still goes through the track's own pages: OSC and OUTPUT are the sound's
  OSC and OUTPUT, the engine's own pages by their place (one it lacks: --).
- **A lock without a note:** on a page other than the grid, hold a step that is off and lock it: it stays off and
  changes the sound as the song passes it, without a note (a pad's long chord moving under it). It changes only what
  it locks: the locks of the step that played before stay (CUTOFF moving under that step's own MORPH).
- **SLIDE** (hold the step first, then hold EDIT and turn K4): the step's locks are reached gliding, over SLIDE of the track's steps (1 to 64; OFF
  as it comes), from the values sounding before. A filter sweeps from one step to the next, a morph drifts over a
  bar over steps that are off. TYPE, CURVE, RANGE and a step's sound still change at once. The glide runs until it
  arrives or the track's next step plays (that step's locks, or the track's knobs, come at once); a step that locks
  without a note takes over only the knobs it locks, and one with a SLIDE of its own glides on from where the last
  got to. SLIDE is the step's own, as a lock is (SLIDE 4, SLIDE OFF).
- **MICRO** (hold the step first, then hold EDIT and turn K1): the step plays sooner or later than its place, -50 % to
  +50 % of a 16th, whatever the track's SPEED. A few percent late on a snare lays it back, a hat a little early
  pushes. SWING comes on top. The step's locks move with it. The first step after PLAY, and of a pattern that comes in after
  another, cannot be early.
- **RATCHET** (hold the step first, then hold EDIT and turn K2): the step's notes are played 2, 3, 4, 6 or 8 times,
  evenly over its DURATION. X4 on one step is a roll of 64ths, X3 on a step two long a triplet. The next step that
  plays ends the rest. A track whose arp is on plays its step once: the arp repeats it already.
- **FLAM** (RATCHET's first value, one click right of OFF): a hit half as hard, 25 ms before the step's own at any tempo.
  The step's own stays in its place. It is two sticks on a snare, one just ahead of the other. The first step after
  PLAY, and of a pattern that comes in after another, plays without the soft hit.

![The grid, D4's step held and then EDIT: MICRO +25%, RATCHET X4, COND 1:2 and SLIDE OFF on the knobs; the step's cell cut in four with a mark right of its middle, a step before it marked left of its middle, the last one cut in three](img/screen-micro.png "A step's own: MICRO, RATCHET, COND, SLIDE")

- **A condition** (ALGO, a step held; or EDIT too and K3): whether the step plays this time through the track. Turn ALGO left for a
  chance, 95 % down to 5 %, drawn each time. Turn it right for a ratio from 1:2 to 8:8, where A:B plays on the A-th
  of every B passes (1:2 the first of every two, 3:4 the third of four); further right come 1ST (only the first pass
  after PLAY, or after the pattern comes in; A:B counts from there too), NOT 1ST (every pass but the first), FILL and NOT FILL (below). In the middle it is ALWAYS, as it comes. A step that doesn't
  play this time leaves its locks too. The screen says COND 50%. A 16-step track with a 1:8 on a fill plays a bar
  that comes back every eight.

![Step mode on CHORDS' FILTER page, step 1 held, ALGO turned: COND 50% in the bottom band](img/screen-cond.png "A step's condition")

- **FILL:** hold SEL while the song plays, longer than a tap. As long as you hold it, the steps with the condition FILL
  play and those with NOT FILL don't; let go, it is the other way round again (FILL ON, FILL OFF). Put a roll on FILL
  and the plain beat it replaces on NOT FILL, and SEL brings the break in at any moment, on every track at once. The
  page stays as it is; a tap of SEL is still the mixer.
- **ALL locks: every step at once.** Hold SEQ on a page that locks (step mode or not) and turn a knob: the lock is on
  every step of the selected track, the whole pattern's (ALL FOLD 45). It is one lock, however long the track. A
  step's own lock of that knob goes over it; past that step, the ALL lock again, not the track's own knob. While SEQ
  is held the page shows the ALL locks. Hold SEQ and turn PRESET for the whole pattern's sound of the track (ALL
  STEPS at the browser's foot): every step plays it, a step's own sound over it. SEQ held, then EDIT: the track's
  ALL locks cleared (ALL LOCKS CLEARED). A condition, SLIDE, MICRO and RATCHET are a step's alone. Letting SEQ go after any of
  these leaves step mode as it was.
- **Recording the knobs:** recording live (REC while playing: on a page whose knobs lock, it stays there, out of step mode; in step
  mode or elsewhere it shows HOME, so open the knob's page), hold REC and
  turn a knob: it locks the step playing, heard at once; a move over several steps locks each of them. Let REC go
  after and recording goes on; a tap on REC still stops it. A knob turned without REC held only changes the sound.
  A controller coming in over MIDI locks the step the same way, without REC held (section 10).
- **Copying a step:** hold a step and press OCT-: it is copied (COPY STEP 3), its notes, locks, condition, SLIDE,
  MICRO, RATCHET and sound. Hold one step or several, on any page of step mode or on the grid, and press OCT+: each becomes the copy
  (PASTE STEP 5, PASTE 3 STEPS), its own notes and locks gone. HOME + SEQ undoes it. A synth track's step goes to a
  synth track, a drum's to a drum track (which plays its own drum's note). OCT- and OCT+ with no step held change the
  page.
- **Clearing:** hold EDIT and press a step's white key: its locks go, its sound, condition, SLIDE, MICRO and RATCHET with them. A
  step tapped off loses its locks too; clearing a track (SEQ held, REC) clears its locks, ALL locks too. HOME + SEQ
  undoes each.

![A step's own sound: step mode on the OSC page, CHORDS' step 3 held and PRESET turned; the browser for it, open on PAD; SWARM's TERNY chosen, INIT over it, MYRNOHRAD and DONETSK under it; at its foot STEP 3, 10/29](img/screen-step-sound.png "A step's sound")
![The step held again: the page shows its sound, SWARM (in the header lit, under the tabs, its icon), its tabs, OSC first; DENSITY 35 and RANDOM 97 locked over it (marked), LENGTH its own 30; STEP TERNY, STEP 3 LOCKS 3 TERNY in the bottom band](img/screen-step-knobs.png "Its knobs")

In step mode a step with locks has a white mark at its foot. A pattern holds up to 512 locks, saved with it (a step's
sound is one; an ALL lock is one for every step; MICRO and RATCHET take one each). Patterns saved before 0.35 load as they were, with no locks. An older Terykons loads a pattern without
any of its locks if the pattern has a step's sound (Terykons before 0.51), a CUTOFF lock (before 0.52), or a lock on
RESONANCE, TYPE, ENV AMT, KEY TRACK, PAN, or the mixer's FILTER or RESONANCE (before 0.53), a drum's CLICK or
COLOR (before 0.60), or a VEL lock, a condition, a SLIDE or an ALL lock (before 0.62); before 0.62 every track also
plays at 1/16, whatever its SPEED. Terykons 0.62 to 1.1.1 plays a step with a MICRO or a RATCHET on its place and once,
and one with FILL or NOT FILL every time; saved there, the pattern still has them for 1.2.
Terykons 1.2 to 1.10 plays a step with FLAM as one hit.

### Playing (PLAY)

PLAY starts from step 1 (on SONG, the song: section 4); PLAY again stops, and every note it holds ends. PLAY's green LED flashes on each beat,
longer on the first of each bar. A step's note lasts its length in steps, ending an eighth of a step before the
next. SWING delays every second step: 50 % is straight, about 67 % a triplet feel, 75 % the most. Each track has its
own (K2 on the selected one), or follows the pattern's (SEQ held and K2 sets that one and makes every track follow
it): a swung hi-hat over a straight kick, say.

### Patterns (HOME held, K4)

![HOME held: the sixteen patterns, pattern 1 playing (lit), pattern 2 next (blinking), pattern 3 with steps (underlined), the others empty (dim); under them OCT- COPY, OCT+ PASTE, REC CLEAR, EDIT RELOAD, SEQ UNDO](img/screen-patterns.png "The patterns")

There are sixteen patterns. Each has its own steps and, for each track, its LENGTH, SWING, SPEED and locks, and the
mixer's compressors (SIDECHAIN). The sound of the tracks (their engines, knobs and voices), the mixer, the effect and
the TEMPO are the song's, the same whichever pattern plays, unless a pattern has its own (section 4, PATTERN).

- **HOME held** shows the sixteen for as long as it is held, and the white keys light them: the one playing lit,
  the next one blinking, one with steps mid, an empty one dim; a small square marks one with something of its own (PATTERN).
  A white key picks that pattern. (HOME tapped changes
  the page, on its release.)
- **HOME + K4** picks the pattern after the one playing (or the one queued), or before it, and shows the sixteen for a
  moment.
- **A MIDI program change** 0 to 15 (any channel, over USB, TRS or Bluetooth) picks pattern 1 to 16.
- **A chain:** HOME held, white keys one after another: those patterns in that order, round, each coming in at the
  end of the one before. Each pattern goes in once: a key pressed again is not added, so a pattern picked twice is
  still just that pattern. Stopped, the chain starts from its first at once; playing, its first is queued. The
  grid's bottom line shows CHAIN and its patterns, the one playing lit. **Stopping keeps it:** the pattern it was on
  stays, and PLAY goes on with the chain from there. One pattern picked by hand (HOME and one key, HOME + K4, a
  program change) ends it, and a song playing too; to end it and keep playing as you are, HOME and the key of the pattern playing. The chain is
  kept with the settings, across a restart.
- **Copy, paste, clear**, as on Elektron's machines, with HOME held: **OCT-** copies the pattern playing (COPY and its
  number at the grid's top), **OCT+** pastes the copy into the pattern playing, **REC** clears it (every step, lock,
  LENGTH, SWING, SPEED and compressor as an empty pattern's, its own parts the song's again; REC kept down, the sounds
  and the mixer too: Clearing a pattern, above). The copy takes the
  pattern's own sounds, mixer, effect and tempo with it. To copy one pattern into another: copy it, pick the other, paste.
  **Paste asks first:** the first press says PASTE INTO 2? OCT+ AGAIN (its
  hint lit at the grid's foot), the second, HOME still held, does it; HOME let go or a pattern picked, nothing is
  done. Clear does not ask: HOME + SEQ brings it back. A paste or a clear is heard at once, playing or not (the tracks go on from where they are), and is saved as
  any edit. The octave, REC and the page stay as they were. The copy is kept in the flash across a restart (PASTE then
  no longer knows its number); PASTE NOTHING COPIED if there is none.
- **A track:** hold SEQ and press OCT-: the selected track is copied (COPY S1; the patterns' grid shows COPY 3 S1).
  Select another track, hold SEQ and press OCT+ twice (PASTE S1 INTO S2? OCT+ AGAIN): it takes the track's steps,
  LENGTH, SWING, SPEED and locks (its ALL locks too), its own gone; another pattern's too, picked meanwhile. SEQ let
  go after the first press: nothing is done. A synth track goes to a synth track, a drum track to a drum track (SYNTH
  TRACKS ONLY, DRUM TRACKS ONLY). The track copy and the pattern copy share their place: after HOME + OCT- (or a restart), SEQ +
  OCT+ pastes the copied pattern's track of the same name (S2 from its S2). HOME + SEQ undoes the paste.
- **Reload:** HOME held, **EDIT** twice (RELOAD PATTERN 1? EDIT AGAIN) brings the pattern back as it was last saved:
  when you came to it, or at the last SAVE. Play it to pieces, then reload. HOME + SEQ undoes the reload too. RELOAD
  NOTHING CHANGED if it is as saved.
- **Undo:** HOME held, **SEQ** brings the pattern back as it was before the last thing that took something from it: a
  paste, a clear, a reload, a track's clear (SEQ held, REC) or paste, its ALL locks cleared (SEQ held, EDIT), a track doubled or halved, a step turned off,
  pasted or its locks cleared, a take recorded (all of it, from its first note), an erase while recording, the steps'
  sounds PRESET chose: UNDO PATTERN 1. Again, it is done
  again (REDO), and so on. What the pattern has of its own (PATTERN) goes and comes back with it, a demo's tempo and
  effect too. If a preset replaced a track's sound since (PRESET
  turned), that sound comes back instead: UNDO S1 SOUND. SEQ UNDO at the grid's foot is lit while there is
  something to undo. A pattern's lasts while that pattern plays: another pattern picked (or a chain moving on), and UNDO
  NOTHING (or, after a clear with the sound, that sound alone). It is kept in RAM, not across a restart.

Stopped, the pattern changes at once. Playing, the one picked is queued (NEXT, blinking) and comes in at the end
of the pattern playing: when its longest track with steps (in time: LENGTH times SPEED) comes round (a pattern with no steps: every 16 steps).
Every track then starts from its first step. Picking the one playing again takes the queued one back. The queued one shows in the header under the current number (>2);
what it has of its own (PATTERN) and the compressors come in on its first step.

A pattern you leave is saved by itself, edits and all; while playing it is written into the flash a little at a
time, without a gap in the sound, and the next one comes in once it is (a moment, at most a pattern later). An
empty pattern starts with every track 16 steps long. A new FM-1's first six are the demos (section 4, DEMOS).

### Timing and MIDI

The sequencer's notes land within half a millisecond (a 24-sample grid), not on the 5.8 ms audio blocks. Over USB
MIDI, and Bluetooth when it is on, it sends each track's notes on its channel (S1 to S4 on 1 to 4, D1 to D4 on 5 to 8, as the keys of the track
selected) and, while it plays, Start, 24 clocks a quarter note and Stop. A MIDI clock coming in (USB, TRS or Bluetooth) leads
it: Start, Continue and Stop start and stop it, its tempo shows on HOME (MIDI CLOCK), swing still applies; half a
second without a clock, the sequencer's own TEMPO takes over again. This is as it comes: GLO's MIDI page sets each
track's channel (or OFF), and its CLOCK whether the clock goes out and whether one coming in leads (section 4).

From a key, or a MIDI note coming in, to its sound takes about 12 to 17 ms: two blocks, and what is left of the one it
came in. The notes and the clock the FM-1 sends leave 6 to 17 ms before its own sound of the same step; if another
instrument sounds early beside it, delay that one's track in the DAW.

SAVE keeps the pattern playing too, its locks with it (section 9). A pattern saved by 0.17 or earlier loads as
pattern 1, with its tempo (0.15's single track as S1; 0.16's with the drum tracks empty).

---

## 6. The engines

![The engines' poster: every engine's icon at its biggest (its splash), a moment after a note, each in its own colour: the 21 synth engines in ALGO's order, then a drum track's six drums](img/readme-icons.png "The engines' icons")

ALGO steps a synth track's engine through 21 engines of Plaits, in Plaits' own order: its first ones, then the eight
its firmware 1.2 added. Its three drums, KICK, SNARE and HI-HAT, are the drum tracks'; a pattern from before with one of
them on a synth track keeps it and plays as it did. K1 is TIMBRE, K2 MORPH, K3 HARMONICS; their screen labels describe the engine
(FM 2-OP: INDEX, FEEDBACK, RATIO; WAVESHAPE: FOLD, ASYMMETRY, CURVE). What they do, engine by engine, is below.

**ALGO remembers:** an engine left with its extra controls turned (EDIT's pages after OSC) or a preset on keeps them,
two engines a track, the latest. ALGO back on it brings them back, and its preset's name (marked * if the sound was
edited). Engines turned through on the way, left as they came, are not kept, so they push nothing out. An engine not
kept comes fresh: its extra controls AUTO, the preset CUSTOM. A drum track keeps SHAPE for each of its six drums. The
memory is in RAM: a restart clears it.

On a drum track ALGO steps among six drums alone, each with its DRUM and SHAPE knobs (section 4):

| Drum | What it is |
| --- | --- |
| KICK | Plaits' analog kick: a pulse into a resonant filter, its pitch pushed by PUNCH and SWEEP, then DRIVE |
| SYN KICK | Plaits' second, digital kick (its AUX out): a sine with a pitch envelope (PUNCH its depth, SWEEP its time) and dirt (DRIVE) |
| SNARE | Plaits' analog snare: the drum's modes and the snares' noise (SNAPPY) |
| SYN SNARE | Plaits' digital snare: an FM drum (TONE: its FM) and noise |
| HI-HAT | Plaits' metallic hi-hat: six square waves through a band-pass and a swing VCA |
| RING HAT | Plaits' second hi-hat: ring-modulated noise, a linear VCA |

| # | Engine | TIMBRE (K1) | MORPH (K2) | HARMONICS (K3) |
| --- | --- | --- | --- | --- |
| 1 | ANALOG | Square: narrow pulse, square, then hard-sync formants | Saw: triangle to saw, then a widening notch | Detune between the two waves |
| 2 | WAVESHAPE | Wavefolding | Asymmetry | The shaper's curve |
| 3 | FM 2-OP | Modulation index | Feedback: rough one way, chaotic the other | Frequency ratio |
| 4 | GRAIN | Formant frequency | Formant width and shape | Ratio between the two formants |
| 5 | ADDITIVE | Which harmonic is strongest | Shape of the bumps, wide to narrow | Number of bumps in the spectrum |
| 6 | WAVETABLE | Row in the table | Column | Bank: four smooth, then four stepped |
| 7 | CHORDS | Inversion and transposition | Waveform: string and organ, then a wavetable | Chord type |
| 8 | SPEECH | Species: the formants, from giant to chipmunk | Phoneme, or the part of the word | Vowels (formant, SAM, LPC), then banks of words |
| 9 | SWARM | Density of the grains | Grain length and overlap | Pitch randomness |
| 10 | NOISE | Clock frequency | Resonance | Filter: low-pass, band-pass, high-pass |
| 11 | PARTICLE | Density of the particles | Filter: an all-pass reverb, then resonant band-pass | Frequency randomness |
| 12 | STRING | Brightness of the excitation | Decay | Inharmonicity, the material |
| 13 | MODAL | Brightness of the excitation | Decay | Inharmonicity, the material |
| 14 | KICK | Brightness | Decay | Attack sharpness and overdrive |
| 15 | SNARE | Balance of the drum's modes | Decay | Tone against noise |
| 16 | HI-HAT | High-pass cutoff | Decay | Metal against noise |
| 17 | VA VCF | Filter cutoff | Waveform and sub level | Resonance and character, smooth to harsh |
| 18 | PHASE DIST | Amount of distortion | Its asymmetry | Its frequency |
| 19 | 6-OP FM 1 | Brightness (the modulators' level) | The envelopes' times: faster to the left, slower to the right | One of 32 patches: basses and synths |
| 20 | 6-OP FM 2 | Brightness | The envelopes' times | One of 32 patches: keys, plucks, percussion |
| 21 | 6-OP FM 3 | Brightness | The envelopes' times | One of 32 patches: organs, pads, strings, brass |
| 22 | TERRAIN | Radius of the path | Offset of the path | One of eight terrains, blended |
| 23 | STRING MCH | Chorus and filter | Waveform | Chord |
| 24 | CHIPTUNE | The chord's inversion; with CLOCK ON a note of the arpeggio for each note played, in no tempo | Pulse width and sync | Chord |

The chords of CHORDS, STRING MCH and CHIPTUNE, as K3 goes from 0 to 100: octaves, 5, sus4, m, m7, m9, m11, 69, M9, M7, M.

### How a note plays each engine

Plaits has a trigger input; in Terykons a note is the trigger, in three ways:

- **Held:** most engines simply sound for as long as the note is held, and the envelope shapes them.
- **Struck, then sounding on:** STRING and MODAL are struck when a note begins and kept ringing while it is held
  (as on Plaits with nothing in its trigger input), then ring out with the envelope's release.
- **A gate:** KICK, SNARE and HI-HAT are struck by each note and decay on their own; the 6-OP FM banks play their
  patch's envelopes, which release when the key is let go; SPEECH speaks a word with each note when HARMONICS is among
  the word banks; PARTICLE starts afresh with each note.

The velocity is also Plaits' accent: the engines that strike strike harder and brighter. On a drum it acts twice, on the hit
(ACCENT) and on the level. On a synth track Plaits'
second output (AUX) is heard only as far as OUTPUT's AUX MIX blends it in (section 4); at 0 it is not used. The
engines run as on Plaits, 12 samples at a time, at the FM-1's 44.1 kHz.

### Levels

The engines play at about the same loudness at their defaults (measured: the level while a note is held, a drum by
its peak). Some change level with a knob by nature: SWARM, PARTICLE and NOISE with their density or clock, MODAL with
TIMBRE (its exciter thins to a sparse crackle below the default), the 6-OP FM patches from one to the next.

---

## 7. The effect (FX)

![The HALL page while the pattern plays: its tabs HALL, TAPE, ECHO, MASTER, GLUE, EQ; S1 CHORDS over the sky; the terricons and the mine across the pond, mirrored in it; a note's white ring in the middle, the tail's rings around it; AMOUNT 40, TIME 60, TONE 45, DIFFUSE 70, small, in the bottom band; ECHO 1/8. 375 MS, FX ON](img/screen-fx-hall.png "HALL")
![The TAPE page: the rings on every other row (VINTAGE); QUALITY VINTAGE, DIFFUSE 70, MOD 60, HALL 40](img/screen-fx-tape.png "TAPE")
![The ECHO page: the echoes' thicker rings, an eighth dotted apart; AMOUNT 30, TIME 1/8., FEEDBACK 45](img/screen-fx-echo.png "ECHO")

Terykons' effect is an echo in time with the tempo and the reverb of Mutable Instruments Beads, both coloured by Beads'
media: digital, vintage or tape. The tracks go into it by their SEND (the mixer, section 4), in mono; each track's
own sound is always heard whole beside it. The echoes go on into the reverb; the echoes are the same on both sides, the
reverb is in stereo. A demo brings an effect of
its own (section 4): turned while it plays, the demo keeps it.

FX opens its pages; pressed again, the next: HALL, TAPE, ECHO, MASTER, GLUE, EQ, round (FX held, SELECT jumps among them; held alone it is [LIVE](#live)). From another
page, FX goes back to the one shown last. The first three pages show the lake, their tabs over it, the selected track over its sky; MASTER, GLUE and EQ are in section 4. Their four
knobs are small, in the bottom band (as the mixer's; K4 is DIFFUSE on HALL, HALL's AMOUNT on TAPE and ECHO, GAIN on MASTER, MIX on GLUE, MID FREQ on EQ); under them are ECHO's time as a note value and in milliseconds at
the tempo, whether the effect is on, and CPU.

**On and off:** each AMOUNT is a send: how much goes into the reverb, or into the echo. With one at 0 nothing goes
into that one; what is in it rings out, and once it has died away it is off and costs nothing: ECHO alone takes a
fraction of the time both take. With both off the effect is off (as it starts). FX is half lit while the effect
runs.

### The lake

![The lake while the pattern plays, in the simulator: HALL, then ECHO; the terricons and the mine across the pond, mirrored in it, the notes dropping into the water, the echoes following, the tail rippling](img/fx-lake.gif "The lake")

The effect's pages show what it does: a pond in HOME's mining town (section 5), by night or by day as SKY has it (the
moon and the stars, or the sun and two clouds). HOME's terricons stand round it in their places, smaller, a track's
each, rock with its colour on the rim: the drums' on the far bank, the synths' in front on the shore, each growing as
its track sounds, as on HOME (a track with no step has none; a muted one is grey). Far off on the horizon stands the
mine, a chimney and HOME's headframe, its sheaves turning as the song plays. All of it is mirrored in the water, and
the horizon flares at each kick. What is on the water is the effect's:

- **A drop:** a note going into the effect (its track's SEND above 0) falls into the water, a white ring as bright as
  it is loud. A chord is one drop.
- **The echoes:** ECHO's repeats follow it, TIME apart, thicker rings in the theme's colour, the first as strong as
  AMOUNT sends, each next weaker by FEEDBACK.
- **The tail:** HALL's reverb ripples on as long as it sounds, fainter rings, more of them as DIFFUSE is higher,
  brighter as TONE is, carried further as TIME is longer.
- **MOD** sways the rings, and the reflections while the water moves. **QUALITY** shows as the medium: VINTAGE's rings
  on every other row, CLEAN TAPE's wavering, DIRTY TAPE's broken up over a grain.

The page's own part is the brighter: the tail on HALL, the echoes on ECHO, both on TAPE. By day the rings are drawn
darker than the bright water. With nothing going in the water is still, and nothing is redrawn.

### HALL

| Knob | Parameter | What it does |
| --- | --- | --- |
| K1 | AMOUNT | How much goes into the reverb (Beads' REVERB curve); the mixer's RETURN is the same knob |
| K2 | TIME | How long the tail lasts: a small room at 0, a long hall at 100 |
| K3 | TONE | The tail's colour: dark at 0, bright at 100 |
| K4 | DIFFUSE | As on TAPE |

### TAPE

| Knob | Parameter | What it does |
| --- | --- | --- |
| K1 | QUALITY | The echo's and the reverb's medium (below) |
| K2 | DIFFUSE | How the reflections blur: distinct at 0, a smooth wash at 100 |
| K3 | MOD | The tail's slow movement: still at 0, Beads' shimmer around 60, a chorus-like drift at 100 |
| K4 | HALL | HALL's AMOUNT |

| QUALITY | The sound |
| --- | --- |
| DIGITAL | Clean |
| VINTAGE | 12 bits: a little grit in the echoes and the reverb |
| CLEAN TAPE | Saturated, a little wow and flutter; the echoes and the tail darker |
| DIRTY TAPE | 8-bit μ-law, saturated, the full wow and flutter: hiss and wobble |

QUALITY colours only the effect: the dry sound stays clean. Off DIGITAL the reverb is longer and darker, as on Beads.

### ECHO

| Knob | Parameter | What it does |
| --- | --- | --- |
| K1 | AMOUNT | How much goes into the echo |
| K2 | TIME | The echo's time as a note value at the tempo: 1/32, 1/16T, 1/16, 1/8T, 1/16., 1/8, 1/4T, 1/8., 1/4, 1/2T, 1/4., 1/2 (T a triplet, . dotted) |
| K3 | FEEDBACK | How many repeats: one at 0, on and on near 100 (on the tapes a little over: the saturation holds them) |
| K4 | HALL | HALL's AMOUNT |

The echo follows the tempo (a MIDI clock in too). Its line holds 1.1 s (0.8 s while BT AUDIO is on): a time longer than that, at a slow tempo, is
halved until it fits, still in time. Turning TIME glides to the new time, as a tape does, its pitch bending on the way.
Its repeats darken as they go round, more on the tapes.

The effect starts with both AMOUNTs at 0 (off), TIME 40, TONE 55, DIGITAL, DIFFUSE 70, MOD 60, ECHO at 1/8. and
FEEDBACK 35.

---

## 8. Voices and velocity

![A chord on CHORDS, its sound page](img/screen-playing.png "A chord on CHORDS")

**VOICES** (GLO, K1): the FM-1 has four voices for the synth tracks, each its own engine, shared out among them:
each track none (OFF), one (MONO) or up to four (POLY), four in all. Each track starts with one, so at first none
is free. Turning a track's VOICES up takes a free voice, else one from a track that has more than one (the one with
the most); never another track's last voice, which would leave it silent. With none to take, VOICES stays as it was
and says NO VOICE FREE: turn another track down first (to OFF to free its voice). Turning a track down leaves the
voice free. GLO shows each track's voices and those free above the knobs. A track at OFF plays nothing (its steps
still go out on MIDI); HOME's bottom band says NO VOICE in red while it is selected. Each drum track has a voice of
its own besides (VOICES shows DRUM): a new hit strikes it afresh.

**STRING, SPEECH and PARTICLE** need far more memory than the other engines, enough for two voices at once over all the
synth tracks. A third note takes the place of an earlier one, a released one first, then the oldest held; of three that
begin at the same moment the first two sound. VOICES turned past 2 on such a track says so: BUT ITS SOUND 2.

- **POLY:** each note takes one of the track's voices: a free one first, then the quietest released envelope weighted by velocity, then the
  oldest held. The same note played again takes its own voice back.
- **MONO:** one voice, the last note wins, each new note with an attack of its own; let go of it and the voice goes back
  to the note still held, without a new attack; let go of the last one and it releases.

Changing VOICES lets go of the notes of the tracks whose voices it moves; the others play on. All the voices add up through a soft limiter, so a loud chord bends rather
than clips.

**VELOCITY** (GLO, K2): ON, the keys play as they land; OFF, every key plays at 100, and sends 100 over MIDI too.
MIDI coming in keeps its own velocity either way. The velocity sets a voice's level and how hard it strikes, and,
with FLT MOD's VEL, how bright a synth track's filter is (section 4).

The keys' pressure goes out over MIDI as polyphonic aftertouch. On a synth track it also opens the filter, by up to 2
octaves (section 10).

---

## 9. Saving

### The presets' browser (PRESET)

![The browser on S1: PAD filled among the kinds, INIT of CHORDS chosen, OLEKSANDRIVKA and MARINKA under it; at its foot PRESET NEXT SOUND 1/28, OCT- OCT+ OTHER KIND, HOME+SEQ PUT IT BACK](img/screen-browser.png "The presets' browser")

Turning PRESET opens the browser over the page, on the kind of the sound playing. The kinds are its tabs: a synth track's
BASS, LEAD, PAD, PLUCK, KEYS, SYNTH and FX, a drum track's KICK, SNARE, HAT and OPEN HAT, and last MINE, the sounds saved
on it. Within a kind the sounds go engine after engine in ALGO's order. Each row shows the engine's icon and the sound's
name; at the right the chosen one's engine, and the bank of those that have one (CLUB, WARM, INDUSTRIAL). On the other pages a bank is
a letter before the name: C HIRNYK is CLUB's HIRNYK.

- **Turning PRESET** moves to the next sound of the kind (round it) and plays it at once, the engine changing with it. Only the track's
  sound changes: its steps, its length, the mixer (VOL, SEND, mute, solo), the tempo and the other tracks stay, and the
  sequencer goes on. Nothing is written to the flash.
- **OCT- and OCT+** go to the kind before and after (SOUNDS PLUCK), an empty MINE passed over. **EDIT held and PRESET
  turned** does the same, from any page.
- **HOME held and SEQ** puts the sound back as it was when the browser opened (UNDO S1 SOUND; again, the preset), while
  it is open and after.
- It closes 3 s after the last turn, or as a page's button is pressed or another track is chosen, keeping the
  sound chosen. ALGO (an engine by hand) closes it too.
- **A sound changed after its preset** (a knob turned) keeps the preset's name with a *. Loading a preset again, or
  saving the sound, clears it.
- **A step held** in step mode and PRESET turned: the browser is for that step's own sound, not the track's
  (section 5, Parameter locks).

**The factory banks' character.** The Club, Warm and Industrial sounds of the synth engines bring their own CHARACTER,
SUB, UNISON and filter model (section 4), each bank its own way: Club clean and tight (a little TUBE drive on
the basses, leads and synths, LADDER on most of them, a little DRIFT on the pads and keys); Warm analogue (TAPE drive on
the basses, leads and synths, plenty of DRIFT, LADDER on most); Industrial hard (DIRTY drive and the DIRTY filter, ACID on its VA-VCF's
acid line). Most leads and synths also carry a SUB an octave down, and a UNISON of two (CHORDS of Club and Warm too), heard
once the track has two VOICES or more. Club's and Warm's pads, keys and plucks have no DRIVE: a
driven voice takes the FM-1 about 2 % more of its time, a chord as many times that. Each sound is about as loud as
it was without them. A sound of these banks kept on a
track from before 0.75 now shows as CUSTOM: it plays as it did, and loading the preset again gives the new one. The
demos, and patterns whose steps play these sounds, play the new ones.

**Sound presets.** ALGO chooses the engine; each engine has seven factory sounds (ten on dedicated hats), and user presets are kept by
the engine and the track kind they were saved on. A sound preset stores its main engine knobs, all additional controls
(the full edited FM patch when applicable), OUTPUT, and on a dedicated drum TUNE, DECAY, TONE, all SHAPE controls and
CLICK, COLOR and BODY or CLEAN; a synth sound also its ARP, its ENV and LFO, its filter (FLT MOD's VEL too) and its CHARACTER, SUB and UNISON (a sound saved before 0.52
loads with its filter open). A Terykons older than 0.52 doesn't read a sound saved by 0.52 or later. Track assignment,
VOICES, FX, tempo and patterns are outside the preset. Synth-track drums and dedicated drums have separate preset lists
because their controls differ.

Hold SAVE for 300 ms to open the 64-slot grid. OCT-/+ chooses one of four pages of sixteen; the sixteen white keys
save the selected track's sound to the corresponding slot, **replacing it if occupied**. A white key pressed before
the grid shows only shows it (KEY AGAIN TO SAVE); press it again to save. Lit slots contain a preset; S/D marks its
track kind. Release SAVE to close. Let go with nothing chosen, SAVE saves the settings, as a tap does; with a page
turned or a name chosen and no slot, it says PRESET NOT SAVED and saves nothing.

**Names.** Every sound is named after a place of Donetsk oblast, Ukraine: a town, a settlement or a village, by its
Ukrainian name in Latin letters (Ukraine's official transliteration). The factory sounds have theirs (WAVESHAPE's
OLHYNKA, KRAMATORSK and MAKIIVKA; each engine's first is INIT). Saving, SELECT turned with SAVE held chooses the
sound's: 145 places from AMVROSIIVKA to ZUHRES, round, the one chosen at the slots' top (SAVE AS BAKHMUT); the white
key then saves it under that name, and the next is offered for the next save. Sounds saved before 0.48 keep their
names (USER 01 to USER 64). The list is the source's terykons/presets/places.h. The modifier keys never play or record
notes.

PRESET QUEUED means the new sound is still in RAM: stop playback and release the notes, then wait for
**PRESET SAVED** before powering off. The pending queue holds eight different slots; PRESET QUEUE FULL asks you to stop
before saving another. Flash writing waits until no voice is active; a write may briefly interrupt an effect tail.
PRESET FAILED leaves SAVE lit; tap SAVE to retry. A firmware update preserves the bank; presets saved by 0.21 import
automatically, retaining their original copy. Preset saving is independent of saving the track settings: the current
track's sound is kept for the next start by SAVE, or by the settings' own save once stopped and quiet (below).

![User preset slots, sixteen white keys per page](img/preset-slots.png)

SAVE stores the octave, each track's engine (a drum track's drum) and OSC values (a drum's DRUM, SHAPE and CLICK), the
synth tracks' VOICES, the MOD and ENV values, the filters, CHARACTER, SUB and UNISON, the arps, VELOCITY, METRONOME and
QUANTIZE, the effect's eight knobs, QUALITY, MASTER's three, GLUE's and EQ's, the mixer (VOL, SEND, PAN and WIDTH, the mixer's FILTER, the
mutes), GLO's MIDI, BT and SCREEN settings and DEBUG's MHz, the TEMPO, the pattern you are on and the chain, and that
pattern's steps; Terykons starts with them at the next power-on. SAVE is lit while something has changed
and isn't stored yet. Writing the settings stops the sound for a moment, so SAVE writes them only when they changed:
save them while the sequencer is stopped. A pattern is written without a gap (section 5), and saved by itself when you
leave it; edits to the one you are on that neither SAVE nor leaving it saved are lost at power-off. A tap on SAVE lights
the white keys one after another, first to last, then all of them for a moment, whatever page is shown; SAVE FAILED
lights none. A firmware update keeps the saved settings.

**The settings keep themselves.** With the sequencer stopped, nothing touched for 2 seconds and nothing heard for 3,
the settings are saved by themselves if they changed: every track's sound, the mixer, the effect, GLO's, the tempo,
the pattern you are on and the chain. Nothing is shown; SAVE goes out if nothing else is waiting. A computer playing
or recording through the FM-1 over USB is not interrupted. They are not saved while a stream of MIDI controllers keeps
changing them, until it stops. A pattern you changed is saved when you leave it or on SAVE, not by itself, so RELOAD
can bring it back. While a pattern plays with its own sounds, mixer, effect or tempo, the settings keep the song's;
the pattern's own are saved with the pattern.

Settings saved by older versions load as follows: saved before 0.61, with every drum's BODY and CLEAN at 0 (the hats as
they were); saved before 0.16, S1 gets their sound and the other tracks start fresh, one voice each; saved by 0.16, the
kit as it comes; by 0.18, with TUNE at the note and SHAPE as Plaits made the drum sound from its HARMONICS; by 0.31 or
before, with their REVERB as HALL's AMOUNT and the effect's other knobs at rest; by 0.12, with the effect at rest; before
1.4, with GLUE OFF and EQ flat. Terykons 1.1 to 1.3 load settings saved by 1.4 without GLUE and EQ; both are gone once
you save the settings there.

### Backup and the librarian

Over the USB cable a computer can keep Terykons' work as files: the sixteen patterns (pattern01 to pattern16), the 64
user sounds (preset01 to preset64), the song (song) and the settings (settings: GLO's, the mixer, the effect, the tracks' sounds, the
tempo, the pattern it was on and the chain). In Chrome or Edge, open the site's companion page
(https://gravkode.github.io/gravkode-fm1/companion/), connect the FM-1 and allow MIDI:

- **Back up all** saves every file in one zip (TERYKONS-version-date.zip). Nothing on the FM-1 changes.
- **Restore from a backup** sends a zip's files back, by name; with **Send only what changed** the ones the FM-1
  already has as they are are skipped. A pattern empty in the backup is emptied. Only while stopped (PLAY): playing,
  the page says so and nothing is written.
- **One file at a time:** download one pattern or sound, or replace it with another, also from another FM-1: a
  pattern copied to another number, a sound passed on. Delete empties a pattern, or the song (an FM-1 with 1.4 or older has none: a backup's song is skipped there). A pattern's file holds its own sounds and
  mixer too (PATTERN); an FM-1 with Terykons 1.2 or older refuses such a file.

What goes over is what is saved (by SAVE, by leaving a pattern, or the settings by themselves): edits not yet saved are not in a backup. A pattern or a sound written from the
computer is written whole or not at all (a cable pulled leaves the old one); the pattern on screen is loaded again,
its unsaved edits gone with it, and the bottom band says USB PATTERN 05 (or PRESET 12). The settings come last: once
the computer has been quiet for 3 s, the FM-1 restarts with them (SETTINGS IN RESTARTING; SAVE does nothing until
then). A sound slot empty in the backup is left as it is (the FM-1 can't empty one). The page is fm1-base's, the same
for every firmware with these services; a script can do the same (base/tools/fm1_companion.py: ls, get, put, rm).

---

## 10. MIDI and USB audio

Over USB the FM-1 is one device, **Terykons FM-1**: one MIDI port in and out of that name, and its sound (below).

**MIDI in,** over USB, the TRS jack and, switched on, Bluetooth: notes play the selected track (a drum track too),
with their velocity, from any channel; or, with GLO's MIDI page's IN at CHANNELS, each track the notes on its channel
(section 4). A program change 0 to 15, on any channel, picks pattern 1 to 16 (section 5). Recording live records the
notes that play the selected track. The last message shows at the bottom of the screen.

**Controllers in** go where a note on their channel would go (the selected track, or with IN at CHANNELS the tracks on
that channel):

| CC | Sets | CC | Sets |
| --- | --- | --- | --- |
| 1 (mod wheel) | LFO DEPTH | 71 | RESONANCE |
| 7 | VOL | 72 | RELEASE |
| 10 | PAN | 73 | ATTACK |
| 16, 17, 18 | the OSC page's K1, K2, K3 (a drum: TUNE, DECAY, TONE) | 74 | CUTOFF |
| 91 | SEND | 75 | DECAY |
| | | 76 | LFO RATE |

- **Values.** 0 to 127 maps to the knob's 0 to 100, as if the knob had been turned on the FM-1. The sound is marked *
  as a knob would mark it, and nothing is said on the screen. A drum track takes the mixer's and the OSC page's.
- **Recording live,** a controller on the selected track locks the step playing, as a knob turned with REC held does
  (section 5). The track's own knob stays as it was.
- **Pitch bend** bends a track by up to 2 semitones either way.
- **Pressure** opens a synth track's filter by up to 2 octaves. This is channel pressure, a held note's polyphonic
  aftertouch, or the FM-1's own keys pressed harder. A sound whose filter is open all the way has nothing to open.
- **64, the sustain pedal,** holds the notes let go while it is down, on its channel, until it comes up.
- **123 and 120** let go every note held on the channel. **121** resets bend, pressure and the pedal.
- **Other controllers** show at the bottom of the screen and change nothing.

**MIDI out,** over USB and, switched on, Bluetooth (the FM-1 has no MIDI out jack), on each track's channel (GLO's
MIDI page; at first S1 to S4 on 1 to 4, D1 to D4 on 5 to 8; OFF: none): the keys' notes (the selected track's), their
velocity and their pressure (polyphonic aftertouch), the arp's notes, and the sequencer's notes; while it plays by its
own tempo, MIDI Start, clock (24 a quarter note) and Stop (CLOCK OUT). No MIDI thru, no CC out.

**MIDI clock in** (USB, TRS or Bluetooth, CLOCK IN) leads the sequencer: section 5.

**Bluetooth MIDI:** with GLO's BT page ON (section 4), a computer or a phone connects to the FM-1 by its name,
Terykons and four characters, and MIDI goes over the air as it does over the cable. Every message out goes to USB and to
Bluetooth at once; a message in is taken from either, and from the TRS jack. The page says WAITING until something
connects, then CONNECTED.

- **On a Mac:** Audio MIDI Setup, Window, Show MIDI Studio, the Bluetooth button; Connect beside the FM-1's name.
  It is then a MIDI device in every app, until it is disconnected or switched off.
- **On an iPhone or iPad:** in a MIDI app's own list of Bluetooth MIDI devices (in GarageBand: Settings, Advanced,
  Bluetooth MIDI Devices). It does not show among the system's ordinary Bluetooth devices.

One computer or phone at a time. The FM-1 does not pair: there is no code to enter. macOS and iOS connect without
pairing; a device that insists on pairing first (some Windows and Android ones) does not connect. Over Bluetooth messages arrive in small bursts, some milliseconds apart: fine for playing,
and for a clock a DAW smooths; the cable is tighter. A clock coming in over Bluetooth is held back, up to 120 ms, so that it
runs evenly. The FM-1 does not itself connect to a Bluetooth keyboard or controller. The sound to Bluetooth headphones is
the page BT AUDIO's (section 4). Windows and Android are not tested.

**USB audio:** the FM-1 is also a USB sound card, 16-bit at 44.1 kHz, no driver needed: ten inputs and two outputs
(GLO's USB page shows them):

- A computer records the mix on inputs 1-2 and each of the eight tracks on an input of its own: S1 on 3,
  S2 on 4, S3 on 5, S4 on 6, D1 on 7, D2 on 8, D3 on 9, D4 on 10 (a multitrack in a DAW). A track's input is its
  voices after its fader (VOL) and the mixer's FILTER, as it plays in the mix, mono, without the effect (that is on
  1-2 alone) and without its PAN (the mix on 1-2 has it; in the DAW a track is placed again on its own). All ten come
  at a fixed level whatever MASTER says: 6 dB under what a full MASTER gives the speaker, so a hot drum stays clean (each
  input has a soft limiter of its own for what still goes over).
  They run on the computer's clock (below) and leave at about the same time as the FM-1's own output. They carry the
  FM-1 alone: the computer's own playback through the FM-1 and the metronome's click are heard but not sent (a DAW monitoring its
  inputs feeds nothing back).
- The computer plays its own sound through the FM-1's speaker and headphones, at MASTER. It is added after the FM-1's
  limiter: with both loud, turn the DAW's output down a little.

**Recording into a DAW.** The FM-1's sound runs on its own clock, 44,117.6 Hz by design (0.04 % fast). Sent as
it is, it would drift from a DAW that records from the FM-1 and plays through another device, and break the recording
every few seconds (clicks, gaps). So the FM-1 converts it to the computer's own clock, exactly 44,100 frames a second
by the cable, and the DAW can play through any device: the Mac's speakers, headphones, or the FM-1 (its output runs on
the computer's clock too). Its buffer is deep enough that a busy FM-1 (the CPU high, the effect on) records without a
hold. The DAW's sample rate must be 44100 (the FM-1 has 44.1 kHz alone): with an output device at 48 kHz, Ableton
refuses ("do not share a valid sample rate"); set that device to 44.1 kHz in macOS's Audio MIDI Setup, or choose the
FM-1 as the output.

**On a Mac, the DAW's Mic Mode must be Standard.** macOS gives each app a Mic Mode of its own: Standard, Voice
Isolation or Wide Spectrum, in Control Center while the app is recording (its orange microphone in the menu bar).
Voice Isolation works on an interface's first two inputs alone and takes a synth for noise: inputs 3 to 10 record
cleanly while 1-2 come as near silence, scraps and clicks. Nothing on the FM-1's side changes that: set the DAW's
Mic Mode to Standard (start the app again if it holds on). The app needs the microphone permission too (System
Settings, Privacy & Security, Microphone).

In Ableton Live, say: Preferences, Audio: Input Device Terykons FM-1, Output Device the one to hear it through
(Terykons FM-1 too, or the Mac's), Sample Rate 44100; in Input Config the inputs 1/2 as a stereo pair and 3 to 10 as
mono; then an audio track for each, its input the track's (3 for S1 and so on), armed. Monitoring the FM-1's inputs in
the DAW while hearing the FM-1 itself plays them twice: leave monitoring off, or MASTER down. Recording takes a little
of the second core's time, after each block's sound is done; the sound is made a block ahead (section 11), so a dense
pattern keeps its voices and the recording its frames.

Ten channels and the output at 44.1 kHz fill most of the full-speed USB the FM-1 has: they come in whole (checked on
an FM-1 and macOS, every frame, the output playing); computers other than a Mac are not tested yet. Checked too: the
ten inputs read alike through CoreAudio's audio unit, a raw HAL IOProc and a stereo client, in Ableton Live 11 (its
Mic Mode Standard) and in iZotope RX.

**Ableton Link** (section 4, LINK) needs no MIDI: the tempo, the beat and start and stop go over the network, the USB
cable's or a Wi-Fi. Sound goes out over Bluetooth to headphones or a speaker (BT AUDIO, section 4); Terykons
takes none in over Bluetooth, and sends none over Wi-Fi.

---

## 11. CPU and its limits

CPU (bottom right) is the smoothed share of each audio block's time used by rendering. Terykons uses both of the
FM-1's cores. With the effect off, the sounding Plaits voices are split between them. With the effect on, it runs on
the second core, a 24-sample chunk behind the voices, while the first renders them; the voices go to whichever core
has room. The second core adds nothing to the latency, and the sound is the same on one core or two. GLO, then OCT-
(the pages go round), opens DEBUG (the last, after GLO, MIDI, USB, BT, BT AUDIO, LINK, SCREEN and DEMOS), where K1 selects one/two-core processing and K2 resets peaks and counters. These two
choices are temporary.

On DEBUG, FPS counts screen updates in the last second, including partial redraws. KNOB and MAX MS show the
latest and longest times from a K1–K4 input read to drawing its update, in milliseconds. K2 resets the maximum.

**396 MHz.** DEBUG's K3 picks the CPU's clock for the next start: 360 MHz (the FM-1's own, as it comes) or 396 MHz, a
tenth more time for the sound. SAVE keeps it, as GLO's settings; switch the FM-1 off and on and DEBUG shows MHZ 396
(NEXT 396 until then; the bottom band says CPU 396 MHZ: SAVE, RESTART). 396 is above what JieLi rate the chip for in
mass production. A short playback test on one FM-1 cannot establish long-term stability. An FM-1
whose start fails starts at 360 the next time (fm1-base's boot guard), and DEBUG shows MHZ 360; turn K3 back, SAVE.
The simulator and the browser always run as at 360.

**A track's load.** The track's card (SELECT, section 5) shows at its right, under the voices, the track's share of the
block's time as it plays: its voices' rendering with their filters (12%), red from 25 %. No number: the track
is silent or its share too small to show. ALGO's splash shows each engine's weight in five bars before you pick it
(section 4). Where the footer's CPU stays at 0 % (the simulator, the browser), the card shows none.

**The filters.** A synth track's filter runs in each of its voices, the mixer's FILTER in each voice of its track;
each costs a few multiplications a sample, a few percent of a core with all of them on. Open (EDIT's) or OFF (the
mixer's), a filter is not run and costs nothing.

**A block ahead.** The sound is made one block (5.8 ms) before it plays. So a block that takes longer than its time, a
chord with drums on one step, say, still plays whole, and the lighter ones after it catch up.

Off (both AMOUNTs at 0, its tails died away), the effect is bypassed and costs nothing. When the blocks fall behind and
do not catch up, or their average stays over 90% of the time, Terykons takes a voice: a synth track's before a drum's;
one let go first, else the oldest. It fades out over 3 ms, so there is no click, and the last voice sounding is never
taken. One heavy block, even a third longer than its time, takes none. A released voice that is silent costs nothing.

DEBUG's PEAK, OVER, SHED and XRUN distinguish peaks, protection cuts and missed audio deadlines. The footer shows
the peak from 90% (PK: the heaviest block so far, nothing lost by itself), a protective cut (SH) or a missed deadline
(XR) until DEBUG K2 or restart.
Fewer VOICES, a lighter engine, or the effect off can reduce
load. Two cores increase capacity but do not guarantee four voices and four drums at every FX setting.

See [DEBUG controls and fields](https://github.com/gravkode/gravkode-fm1/blob/main/terykons/docs/DUAL_CORE_DEBUG.md) and [measured hardware results](https://github.com/gravkode/gravkode-fm1/blob/main/terykons/docs/DUAL_CORE_RESULTS.md).

![The DEBUG page: core status, average and peak load, synthesis and effect times, audio errors and voice cuts](img/screen-debug.png "The DEBUG page")

---

## 12. Troubleshooting

**No sound:** turn MASTER up; some engines are quiet by their settings (MODAL and SWARM with TIMBRE low, NOISE and
PARTICLE thin); a drum or a 6-OP FM patch may simply have decayed.

**A crackle:** see section 11.

**SAVE keeps nothing, or the colours are pale and there is no red:** a newer FM-1 on a Terykons before 0.44.1
(section 1). Install the latest; if Terykons can't start the update, see The installer can't reach it at all, below.

**The sound goes on after the keys are let go:** the effect: a long HALL TIME, or ECHO's FEEDBACK high. Both
AMOUNTs at 0 stop anything new going in; what is in rings out.

**The effect does nothing:** both AMOUNTs at 0, or the track's SEND at 0 (the mixer, section 4).

**The installer doesn't find the FM-1:** a data cable, other MIDI apps and browser tabs closed, Chrome or Edge.

**The installer can't reach it at all,** though the cable and the browser are right: hold REC while switching on. The
screen says UPDATE MODE: this is the chip's own, and the browser's installer, which speaks MIDI, doesn't see it. A script
for a Mac or Linux, fm1_rescue, writes M-VAVE's own firmware back through it (the installer's page has the link:
recovering an FM-1 that won't start). Then install Terykons from the browser as usual.

**The keys play no notes:** step mode is on (SEQ lit, or blinking on another page): HOME, or SEQ until it goes out.

**Only the black keys are silent:** a SCALE is on (ARP's KEYS page, section 4): K2 left to OFF.

**HOME doesn't reach the sound pages:** EDIT opens them; HOME is home (the terricons, TEMPO, PATTERN, SONG).

**Where is LOCK?** There is none: locks are made in step mode. SEQ, then the knob's page (EDIT, LFO, ENV, SEL), hold
a step, turn the knob. EDIT held for 0.4 s says so too.

**A knob changes one pattern only, or a pattern sounds unlike the rest?** The small square by its number: it has its own
SOUND, MIXER, EFFECT or TEMPO. HOME until PATTERN, and turn that knob left for the song's.

**What does a button do held?** Hold it: SEQ, EDIT, HOME and SAVE show their keys after a moment.

**The sequencer plays nothing:** the steps past the LENGTH don't play (they show as dots); a MIDI clock coming in
leads it (MIDI CLOCK on HOME): start it from there.

**A Mac's apps show the FM-1's MIDI port by an old name** (Felucca, FM-1: what ran on it before): macOS keeps the
name it first saw. Unplug the FM-1; in Audio MIDI Setup (Window, Show MIDI Studio) select the grey device of that name
and delete it; plug the FM-1 in again: Terykons FM-1.

**Bluetooth: the FM-1 is not in the list:** GLO's BT page must say ON, WAITING (K1 to the right). Look for Terykons and four characters among
Bluetooth MIDI devices (a Mac's Audio MIDI Setup, a MIDI app's own list on a phone), not among the system's ordinary
Bluetooth devices. CONNECTED already: something else has it, and it takes one at a time. FAILED: K1 left and right,
or switch the FM-1 off and on.

**LINK stays ALONE, or CONNECTING:** over the cable give the computer 20 seconds, then look at Live: Link on at the top left,
Start Stop Sync on in its Preferences, the computer's firewall letting Live through. Over Wi-Fi the computer or the phone
must be in the same network as the FM-1; guest networks often keep their devices apart. "not found": a 5 GHz network, or too far away.

**The knobs or keys read wrong:** hold OCT- and OCT+ while switching on, for the panel's setup.

---

## 13. Credits and licences

- Terykons is built on **fm1-base** (Charles Vestal) and **felucca-bsp** (Leo Kuroshita, Hügelton Instruments),
  MPL-2.0. Its Wi-Fi and its Link are by Henri David,
  Link after the source of Ableton's own library (Copyright 2016 Ableton AG).
- **The firmware as a whole is under the GNU General Public License, version 3 (GPL-3.0-only),** because its Link is.
  Terykons' own files stay under MPL-2.0, each as its first line says. The source: the site's front page links to it.
- Its sound engines are **Mutable Instruments Plaits**, its reverb and tape colours **Mutable Instruments Beads**, and their library
  **stmlib**, by Émilie Gillet, under the MIT License; the notices are in the source
  (`terykons/vendor/plaits/LICENSE`, `terykons/vendor/beads/LICENSE`) and on the site's front page.
- The fonts are Barlow (SIL Open Font License).

M-VAVE and FM-1 are trademarks of their owners, Ableton and Link of Ableton AG. Terykons is not affiliated with M-VAVE,
Mutable Instruments or Ableton.
