# The controls: how the interface behaves, and where the texts differ from it

Terykons 1.6.1 (commit 21cec54). Read out of the code and run in the simulator. The full map is
[docs/data/controls.json](../data/controls.json): 279 entries, every one seen in the simulator; 48 pages and views; the sound pages of
all 24 engines and 6 drums; the panel's layout. Check it against any build in a few seconds:

    python3 docs/tools/check_controls.py --host terykons/build/host/terykons_host

File names without a folder are in `terykons/app/`. "Said" means the words in the bottom band, which the screen reader also
speaks. A page's change is only spoken (PAGE MIXER, 1 OF 5); the screen shows the tabs.

## 1. What the instrument remembers about where you are

Five things, independent of each other. This is why the same key does different things.

| What | Its values | Where |
| --- | --- | --- |
| The page | 41 pages in 9 groups, one group a button; LIVE and MAP are HOME + SEL's | state.c:300 |
| Step mode | off, 1 the grid, 2 the selected track alone. It stays on when another page opens | buttons.c:338 |
| Recording | off, steps (stopped), live (playing), a song (SONG page) | buttons.c:20, song.c |
| A list over the page | the presets' browser, a step's sounds, the patterns, the places for sounds, the tracks, a hint | browser.c:373, patterns.c:792, overlays.c |
| The track | S1 to S4, D1 to D4 | knobs.c:48 |

Playing or stopped changes only what HOME + white key (queued or at once), REC, SEL held and SAVE + white key do.

Each group remembers its page: EDIT (for each track), FX, GLO, ARP and ENV open the one shown last. SEL always opens MIXER, and HOME
the terricons.

## 2. Who gets the input

### In one frame (knobs.c:455)

1. SAVE going down, before the keys: a white key in the same frame is already a place.
2. The keys.
3. The buttons going down, then the buttons let go.
4. SEL held long enough: the fill.
5. The encoders, SELECT to K4.
6. If a button or an encoder moved, the show ends. What moved has already acted.

HOME, SEQ, SEL, EDIT and SAVE act **when let go**, if nothing was done with them held. LFO, ENV, PLAY, REC and OCT act **on the press**.
FX, GLO and ARP open their page on the press; on their own pages they go to the next one when let go.

### A button pressed (buttons.c:103): the first that fits

1. HOME and SEL, in either order: LIVE, or from LIVE and MAP HOME.
2. HOME held and OCT-, OCT+, REC, SEQ or EDIT: COPY, PASTE, CLEAR, UNDO, RELOAD.
3. SEQ held and OCT- or OCT+, the browser closed: the track's COPY, PASTE.
4. The browser open: OCT+ this engine or all, OCT- cancels; another button closes it and goes on to act (EDIT closes it when let go).
5. The button's own work. SEQ held and EDIT: ALL locks cleared. SEQ held and REC: the track cleared.

OCT- and OCT+ themselves (buttons.c:73): SAVE held, the page of places; on SONG, the row copied or deleted; a step held, the step
copied or pasted; step mode, the page of 16 steps; else the octave.

### A key pressed (keys.c:416): the first that fits

1. SAVE held: a place (the first press only shows them, if they are not shown yet).
2. HOME held: a pattern. Black keys are silent.
3. SEQ held, a white key: LENGTH, on every page.
4. LIVE or MAP, a white key: LIVE's own.
5. EDIT held, a white key: that step's locks cleared, on every page but LIVE and MAP.
6. SONG: rows and mutes. The mixer's pages: mutes and solos. Both in step mode too.
7. Step mode: a step, or a track (black keys 1 to 8).
8. The TEMPO page: a tap.
9. A note. Key 1 is F3 (MIDI 53) at OCT +0.

So, with several held, the order is SAVE, HOME, SEQ, LIVE's page, EDIT.

### An encoder turned (knobs.c:307): the first that fits

1. LIVE or MAP: K1 to K4 are theirs, unless HOME or SAVE is held.
2. HOME held: K4 is the pattern. The other knobs work as without HOME.
3. A step held: ALGORITHM is COND; with EDIT held too, K1 to K4 are MICRO, RATCHET, COND, SLIDE.
4. EDIT held: K4 is QUICK or DEEP on 6-OP FM; on other engines it changes nothing and says SLIDE HOLD A STEP FIRST.
5. A step held on the grid: K1 to K3 are its NOTE, VELOCITY, DURATION.
6. A step held on another page, or REC held while recording live: a lock, if the knob locks; with a step held, else LOCK NOT ON THIS PAGE.
7. SEQ held, not on HOME or TEMPO, a knob that locks: an ALL lock.
8. The page's own knob.

SELECT (knobs.c:9): SAVE held, the sound's name; EDIT held, the sound's pages; GLO, FX or ARP held, their pages; SONG, the row; step
recording, the step; else the track. PRESET (browser.c:373): a step held, that step's sound; SEQ held, the pattern's sound for the track;
EDIT held, the next engine; else the next sound.

### Which knobs lock (voices.c:381, params.c:117)

Measured on every page with a step held: `locks` in the JSON.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| OSC (synth) | yes | yes | yes | no (LEVEL) |
| FILTER, FLT MOD (sound) | yes | yes | yes | yes (ENV AMT, CUTOFF) |
| OUTPUT (synth) | no | no | no | **yes** (CUTOFF) |
| ENV, ENV 2 | yes | yes | yes | yes (SUSTAIN, RELEASE) |
| MOD | yes | yes | no (LFO DEST) | yes (CUTOFF) |
| DRUM, SHAPE (drum) | yes | yes | yes | no (LEVEL) |
| CLICK (drum) | yes | yes | yes, where it has a knob | no (LEVEL) |
| OUTPUT (drum) | no | no | no | **yes** (CLICK) |
| MIXER | yes | yes | no (RETURN) | yes (PAN) |
| PAN | yes | no (WIDTH) | none | yes (VOL) |
| FILTER (mixer) | yes | yes | none | yes (VOL) |
| The engine's extra pages, CHARACTER, SUB, UNISON, SIDECHAIN, SC TIME, FX, ARP, RANDOM, GLO | no | no | no | no |

### Times

| What | How long | Where |
| --- | --- | --- |
| A step tapped rather than looked at | under 400 ms | steps.c:539 |
| SEQ's, EDIT's and the step's hint | from 400 ms | steps.c:540 |
| HOME held shows the patterns | from 300 ms | patterns.c:792 |
| SAVE held shows the places | from 300 ms | browser.c:455 |
| SEQ held erases (recording live) | from 300 ms | keys.c:40 |
| SEL held is a fill (playing) | from 200 ms | buttons.c:367 |
| OCT- held clears the song (SONG) | from 900 ms | song.c:186 |
| A message | 1.3 s | text.c:80 |
| The list of tracks, an engine's splash, the patterns after HOME + K4 | 1.5 s | record.c:39, knobs.c:243, patterns.c:28 |
| The browser closes | 3 s after the last turn | browser.c:176 |
| The settings save themselves | stopped, 2 s untouched, 3 s quiet | buttons.c:267 |

## 3. What leaves each mode

| Mode | Left by | And then |
| --- | --- | --- |
| Step mode | HOME; SEQ from the track alone; REC (steps, or live) | HOME; the page it was turned on from; HOME |
| Step mode's other pages | SEQ | the grid, step mode on |
| Step recording | REC; SEQ does not (REC ON REC TO STOP) | REC OFF |
| Step recording | PLAY | live recording, from the first step |
| Live recording | REC let go, nothing locked meanwhile; PLAY | plays on; stops |
| Song recording | REC; PLAY | the patterns play on; stops |
| The song playing | PLAY; a pattern picked by hand | stops; that pattern plays on |
| A chain | one pattern picked by hand | that pattern alone |
| The presets' browser | 3 s; OCT-; any button but OCT+; another track | OCT- alone puts the sound back |
| The mixer's pages | HOME, SEQ or a page's button; SEL after SC TIME | that page; the page MIXER was opened from; for a sound page, the selected track's |
| LIVE and MAP | HOME + SEL, SEQ, or any page's button | what LIVE does stays on until white key 3 |
| A question (PASTE? CLEAR? RELOAD?) | the same button again; HOME (SEQ for a track) let go, a key, or another of the pair's buttons | done; dropped |
| The show | any button or encoder; the sequencer stopping | the page, and the button acts too; a key only plays |

## 4. The state diagram

`trigger / result`. The page buttons (FX, GLO, ARP, ENV, LFO, EDIT, SEL), HOME + SEL
and SEQ work from every page and are drawn once. Recording ends on whatever page is open.

```mermaid
stateDiagram-v2
    [*] --> Home: power on
    state "HOME (terricons)" as Home
    state "TEMPO" as Tempo
    state "PATTERN" as Pattern
    state "SONG" as Song
    state "A button's page (FX, GLO, ARP, ENV, LFO, EDIT)" as Page
    state "Mixer: MIXER, PAN, FILTER, SIDECHAIN, SC TIME" as Mixer
    state "LIVE" as Live
    state "MAP" as Map
    state "Step mode: the grid" as Grid
    state "Step mode: the track alone" as Alone
    state "Step mode on another page" as Lock
    state "Step recording" as RecStep
    state "Live recording" as RecLive

    Home --> Tempo: HOME
    Tempo --> Pattern: HOME
    Pattern --> Song: HOME
    Song --> Home: HOME
    Home --> Page: a page button
    Page --> Page: the same button / next page
    Page --> Home: HOME
    Home --> Mixer: SEL
    Page --> Mixer: SEL
    Mixer --> Mixer: SEL / next page
    Mixer --> Page: SEL after SC TIME / back
    Mixer --> Home: HOME
    Home --> Live: HOME + SEL
    Page --> Live: HOME + SEL
    Live --> Map: white key 4
    Map --> Live: white key 4
    Live --> Home: HOME + SEL, or HOME
    Map --> Home: HOME + SEL, or HOME
    Home --> Grid: SEQ
    Page --> Grid: SEQ
    Grid --> Alone: SEQ
    Alone --> Page: SEQ / back where it was turned on
    Grid --> Lock: a page button, SEL
    Alone --> Lock: a page button, SEL
    Lock --> Grid: SEQ
    Grid --> Home: HOME
    Alone --> Home: HOME
    Lock --> Home: HOME
    Home --> RecStep: REC, stopped
    Grid --> RecStep: REC, stopped / step mode off
    RecStep --> Home: REC
    RecStep --> RecLive: PLAY / with METRONOME COUNT a bar is counted in
    Home --> RecLive: REC, playing
    Grid --> RecLive: REC, playing / step mode off
    Page --> RecLive: REC, playing / stays on a page whose knobs lock, else HOME
    RecLive --> Home: REC / plays on
    RecLive --> Home: PLAY / stops
```

Over any of them, for as long as it is held or shown:

| From | Trigger | Shown | Ends with |
| --- | --- | --- | --- |
| any | HOME held 0.3 s | the sixteen patterns, with OCT- COPY, OCT+ PASTE, REC CLEAR, EDIT RELOAD, SEQ UNDO | HOME let go |
| any | SAVE held 0.3 s, or SAVE and SELECT, OCT or a white key | SAVE AS and a name, 16 places of 64 | SAVE let go |
| any | PRESET turned | the browser | 3 s, or a button |
| step mode | a step held, PRESET turned | the browser, STEP 1 SOUND | the step let go |
| any, not recording live | SEQ held 0.4 s | SEQ HELD | used, or let go |
| any | EDIT held 0.4 s | EDIT HELD | used, or let go |
| step mode | a step held, EDIT held 0.4 s | MICRO, RATCHET, COND, SLIDE on the knobs | EDIT let go |
| any but SONG | SELECT turned | the eight tracks | 1.5 s |
| any | ALGORITHM turned | the engine's splash | 1.5 s |
| playing | nothing touched for SHOW's time (off in step mode, recording, on DEBUG, LIVE and MAP: show.c:217) | the show | a button, an encoder, or stopped |

## 5. The texts against the code

The code was right in every case: it was seen in the simulator. Line numbers of MANUAL.md; the Ukrainian manual says the same a few
lines lower.

### Wrong or misleading

| # | The text | The code | What it should say |
| --- | --- | --- | --- |
| 1 | The panel picture `terykons/docs/img/panel.png` (panel.py:24, :33) and its captions, MANUAL.md:36 and :196: K1 to K3 are THE PAGE'S THREE KNOBS and K4 is PATTERN | K4 is the page's fourth knob on every page that has one; only with HOME held is it the pattern (knobs.c:266) | THE PAGE'S FOUR KNOBS; HOME + K4: PATTERN |
| 2 | The same picture: its screen shows OSC with three knobs, 1/7 and a MIX tab | CHORDS has 9 pages, no MIX, and LEVEL on K4 (seen; screen-playing.png is already right) | Run panel.py again after changing its words |
| 3 | The same picture: HOME is TEMPO | HOME opens the terricons, then TEMPO, PATTERN, SONG (keys.c:327) | HOME, or PATTERNS |
| 4 | MANUAL.md:1306-1310: OUTPUT is among the pages where the screen says LOCK NOT ON THIS PAGE | K4 of OUTPUT locks: CUTOFF on a synth track, CLICK on a drum (params.c:117, voices.c:381) | Name K4 on OUTPUT, and say that K4 locks wherever it stands for a knob that locks |
| 5 | MANUAL.md:204: SELECT is the track "on every page" | On SONG it moves the cursor (knobs.c:37) | "on every page but SONG" |
| 6 | MANUAL.md:104: "the current master BLEND" | The page's knob is MIX (voices.c:174; MANUAL.md:1007 says MIX). MAP's list of targets calls it BLEND (live_controls.c:7) | MIX in the manual; one name in the firmware too |
| 7 | MANUAL.md:1888: "GLO eight times opens DEBUG" | Only if GLO's first page was the last one shown: GLO opens the page it remembers (keys.c:336) | "GLO, then K4 to the right, to the last page" |
| 8 | MANUAL.md:1561-1562: of FX's pages, "K4 is DIFFUSE on HALL, HALL's AMOUNT on the others" | On GLUE it is MIX, on EQ MID FREQ (bus.c:46) | Name the two |
| 9 | README.md:92-98 and :108: no K4 on GLO's pages | K4 walks through them (knobs.c:248) | "next page" |
| 10 | README.md:110, :111: no K4 on PAN and the mixer's FILTER, no K2 on PAN | K4 is VOL on both (params.c:146); PAN's K2 is WIDTH (mixer.c:82) | VOL, VOL, WIDTH |
| 11 | README.md:88: TYPE is LP, BP, HP | Six: LADDER, ACID and DIRTY too (README.md:61 has them) | All six |
| 12 | README.md:81-116: the table of pages has no ENV 2, CHARACTER, SUB, UNISON, LIVE or MAP; README.md never mentions LIVE | They exist since 0.58, 0.71, 0.72 and 1.1 (state.c:300) | Add them. LIVE is missing from the whole page |
| 13 | README.md:45: a drum has six knobs | Also CLICK, COLOR, BODY or CLEAN, LEVEL, ACCENT, HOLD (params.c:241) | "four pages of knobs" |
| 14 | README.md:77, the picture's description: tabs GLO, MIDI, USB, SCREEN, DEBUG and OSC, SHAPE, FILTER, FLT MOD, OUTPUT | GLO has eight pages, WAVESHAPE eight | Take the picture again |
| 15 | terykons/site/index.html:263: "HOME + SEL opens LIVE. Turn K1 to morph between scenes" | On a new FM-1 K1 changes nothing and says EDIT + 1/2 CAPTURE BOTH: both scenes must be captured first (live_controls.c:75) | "Hold EDIT and press white keys 1 and 2 to capture two scenes, then turn K1" |
| 16 | terykons/site/index.html:366: "Turn K4 on HOME for SPEED or on MASTER for HALL" | MASTER is also the volume knob; FX's MASTER page is meant | "on FX → MASTER" |
| 17 | terykons/site/landing.md:10-11: "MIDI goes out and comes in over USB and TRS" | No TRS out; Bluetooth both ways (base/include/plat.h:121) | "in over USB, TRS and Bluetooth, out over USB and Bluetooth" |
| 18 | terykons/site/landing.md:12-13: "HOME advances pages, held HOME with SELECT jumps between them" | EDIT does both; HOME held and SELECT selects a track (knobs.c:9, seen) | EDIT |
| 19 | terykons/site/landing.md:13-14: a piano roll on HOME | HOME shows the terricons; the piano roll is SEQ twice (buttons.c:338) | "SEQ twice" |
| 20 | terykons/site/landing.md:16: "EDIT locks a step's own knobs" | A step held in step mode and a knob turned (knobs.c:307); EDIT opens the sound | Rewrite. The site's front page does not use landing.md, but it is in the repository |

### Left out

| # | The text | What it does not say |
| --- | --- | --- |
| 21 | MANUAL.md:198-219, the table of controls | HOME + SEL opens LIVE: no row says it (HOME's and SEL's neither). It is only in the section on LIVE, :96 |
| 22 | MANUAL.md:200, the keys | They are rows on SONG, mutes and solos on the mixer, scenes and mutes on LIVE; only TEMPO is named |
| 23 | MANUAL.md:201, OCT | On SONG it copies and deletes rows, so the octave cannot be changed there (buttons.c:73); in the browser, with SAVE, HOME and SEQ held it is named in their own rows only |
| 24 | MANUAL.md:167-171, the tabs | LIVE's two, LIVE and MAP. The third word there, BYPASS, looks like a tab and is a sign |
| 25 | MANUAL.md:754-756, :784-785, :822-823, :842-845, :664-666, :1596-1623: the tables of MIXER, PAN, FILTER, SIDECHAIN, SC TIME, MOD, HALL, TAPE, ECHO | K4: PAN, VOL, VOL, RELEASE, DEPTH, CUTOFF, DIFFUSE, HALL, HALL. It is only in "K4 shortcuts", :470-473. GLUE's and EQ's tables have it |
| 26 | MANUAL.md:759, :787, :825 | SELECT chooses the track for K4 as well |
| 27 | MANUAL.md:329, "held 1 s" | It is 0.9 s (song.c:186). Harmless |

Checked and right: the times of 0.3 and 0.4 s, the questions before PASTE, CLEAR and RELOAD, the order of every button's pages, the
hints' words, the lights, SEL's fill, the browser, step recording, the chain, SONG's table, DEEP's nine more pages. The two
power-on combinations (MANUAL.md:239) agree with the code (base/device/main_fm1.c:1734) but the simulator has no power-on.

## 6. What looks like a mistake in the firmware

Nothing was changed. Each was seen in the simulator, except where it says "code".

1. **A held button that had no part in what you did still acts as a tap when let go.** HOME held and FX, GLO, ARP, ENV or LFO: the
   page opens, then letting HOME go throws you back to HOME. HOME held and PLAY: it plays, then TEMPO opens. HOME held and SELECT:
   another track, then TEMPO opens; the same with K1, PRESET or ALGORITHM. SEQ held and PLAY or FX: it acts, then step mode comes on.
   SEQ held and K1 on HOME: TEMPO changes, then step mode comes on, though K2, K3 and K4 beside it do not do that. EDIT held and
   PLAY or OCT+ within 0.4 s: it acts, then the next sound page opens.
   Cause: `home_used`, `seq_used` and `edit_used` are set only by the known pairs (buttons.c:419, :318). A button or an encoder
   used while another is held could set them for all.
2. **Two knobs called LEVEL on one page.** SHAPE of a snare and a hi-hat: K3 LEVEL is the drum's own and locks, K4 LEVEL is OUTPUT's
   and does not (params.c:245, :120). They are two different values under one name.
3. **BLEND and MIX** are one value: MAP's target and the MASTER page (live_controls.c:7, voices.c:174).
4. **EDIT and white keys 9 to 16 on LIVE do nothing**, silently, while 9 to 16 alone mute (live_controls.c:69).
5. **After pasting into pattern 2 the screen says PASTE PATTERN 1**: the number of the pattern copied, after a question that named the
   one pasted into (PASTE INTO 2?). A track's paste names both: PASTE S1 INTO S2 (patterns.c:239).
6. **Two labels are cut:** RIGHT DEP and RIGHT CURV beside LEFT DEPTH and LEFT CURVE (terykons/sound/controls.c:55, :56).
7. **LFO DEPTH** has no percent sign when turned (LFO DEPTH 5) and has one when locked (LOCK LFO DEPTH 1%).
8. **SEQ's hint covers half of what it does:** SEQ and a knob (an ALL lock), SEQ and PRESET, SEQ and EDIT are not in it (overlays.c:24).
9. **On a drum track ARP leads from RANDOM to ARP and ARP 2**, pages where every knob says ARP S1-S4 ONLY.
10. **Looking changes the page.** HOME held to see the patterns and let go unused still opens the next page (MANUAL.md:1409 speaks of a tap only), and
    SEL held while stopped, however long, still opens the mixer. EDIT held for its hint does nothing: the opposite rule.

## 7. Not confirmed

- Where USB, the TRS MIDI jack and the headphone jack are on the case, the size of the plugs, whether the TRS jack is wired as type A or
  B, whether the FM-1's own USB socket is USB-C, and any power switch: no source in the project says. The drawings show the
  top alone. Take them from the device or a photograph before drawing a connector.
- Sizes in millimetres. The layout in the JSON is in the units of the project's drawing (1000 by 640).
- The names printed on the panel are the drawing's (KNOB1, PRESETS, ALGORITHM, PLAY STOP).
- The two power-on combinations, and how the lights look: read in the code.
