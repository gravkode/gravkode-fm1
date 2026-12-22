# Writing Terykons' factory music

What was learned while making the 1.7.0 demos, measured in the simulator (the firmware's own engine). `studio.py` renders a
piece and prints its figures; `club/a.py` is the worked example. Read `docs/audit/storage.md` section 8 for `patternfile.py`.

    export TERYKONS_HOST=.../terykons_host
    cd terykons/music && python3 studio.py render club/a.py        # out/club-a.wav, .10ch.wav (mix + 8 stems), .json; about 2 s

## What a piece is

One pattern (a demo) or several with a Song. Steps are 1/16; a track has up to 64 of its own SPEED (1/16, 1/8, 1/4, 1/2 a step), so a
pad at 1/4 turns over 16 bars while the drums loop 4. Tracks of different lengths make a loop that takes long to repeat.
COND `1:2 .. 8:8, 1ST, NOT 1ST, 5%..95%` varies the passes. FILL / NOT FILL is for the player (SEL held): put a break there in every
demo. MICRO, RATCHET, SLIDE, 512 locks a pattern, 16 different step sounds.

`own(p, sounds, mixer)` gives the pattern sounds and a mixer of its own: everything a sound has (envelope, filter, DRIVE, SUB,
UNISON, DRIFT), no locks spent. A demo must use only this and factory sounds, never a user's preset slot.

## Four voices

The four synth tracks have one voice each. A chord on one voice: CHORDS and STRING MCH (`chord="m9"`: oct 5 sus4 m m7 m9 m11 69 M9 M7 M,
locked a step with `harmonics=CHORD["m9"]`), or a 6-OP patch that is a pad by itself. `voices=(2,1,1,0)` shares them otherwise.
`auto=1` lets TIMBRE, MORPH, HARMONICS do what they say; without it a bank's extra controls hold some of them (on CHORDS the CLUB
bank fixes MORPH).

## Loudness, where it comes from

- VOL is a square: 100 is 0 dB, 80 -3.9, 60 -8.9, 40 -16. Nothing goes over 100, so the balance is made by turning the loud ones down.
- A synth voice peaks at -23 .. -16 dB, KICK at -10, SYN KICK at -13.
- KICK's DRIVE adds loudness, no body (see the low end): 0 -> 60 -> 90 is -28, -19, -15.5 LUFS at the same peak or so.
- FM basses are 5 to 8 dB louder than the analogue engines: LEADERTAPE, MOOGER LOW, SYN-BASS 2, S.BAS 27.7, MORHOL TB1; E.PIANO 1 and
  WINTRHODES too. VA VCF, ANALOG are quieter: help them with SUB (100 adds 1.5 dB and all the bottom).
- A track's DRIVE keeps its level (it fills the sound, no louder). MASTER's DRIVE does too: at 35 to 40 (MIX 80 to 100) it takes 4 to 5 dB off
  the peaks at the same loudness.
- GLUE keeps the level on an open mix only. On one already dense it takes 2 to 3 dB of loudness away and lets the attacks through (a higher crest)
  with a slow ATTACK (46 to 60); with a fast one (10 to 28) it gains a little and lowers the peaks. Measure with it at 0 first.
- The output bends softly over -6 dB (a limiter with a knee), so it never clips hard; still keep the true peak at -3 or lower.

**The gain is made last and clean: MASTER's GAIN** (`Master(gain=7.5)`, 0 to +12 dB, after GLUE and EQ). The first round of 1.7.0 made it by EQ,
all three bands up by 8 to 12 dB, and by DRIVE 40 to 92. The user heard it at once: an overloaded top and middle, no body in the kick and the
bass. The three bands do not meet: LOW is a shelf under 120 Hz, HIGH one over 7 kHz, MID a narrow bell, so 120 to 500 Hz stayed behind. So:

- **EQ is for colour, +-3 dB at most.** MASTER's DRIVE 15 to 30, GLUE 0 to 35 with a slow ATTACK (40 to 60): the crest stays at 10 to 13.
- GAIN 6 to 10 then gives club -14 to -15, electro and acid -14 to -15, hard techno -13.5 to -14.5, ambient -19 to -21 LUFS.
- LUFS is not the aim, the balance is. If it takes DRIVE to get there, stay quieter.

## The low end, first of all

- **KICK is nearly a sine at its note**: 90 to 180 Hz stay 12 dB under 45 to 90 whatever its knobs do (DRIVE 95, PUNCH 100: the same). One
  hears it on a subwoofer only. **SYN KICK has a body**: at TUNE 45, TONE 80, DECAY 60 to 70, PUNCH 70, SWEEP 48, CLICK 62 the two bands are
  -2 and -5 dB. DECAY longer: more bottom (80: -1, -8.5), PUNCH and SWEEP up: more body. Its DRIVE does nothing but leave an offset: 0.
- **A driven KICK can have a body too**: its mixer FILTER at 61 to 63 (high-pass) with RESONANCE 50 to 60 rings over its note and brings 90 to 180 Hz up by 3 to 8 dB; the
  dirt stays, and it is dense: next to it the bass can stand at VOL 80 to 100 with a crest of 11 to 12. At 58 it does nothing yet, at 65 the note itself goes. TUNE it to the key first.
- SYN KICK peaks at -13 dB, 26 LUFS under: VOL 100, and everything else comes down around it (synths 55 to 70, hats 40 to 50, claps 55 to 60).
- The bass has to be heard at 90 to 250 Hz too, not only felt: SUB for the bottom, DRIVE TUBE, a CUTOFF that lets the second to fifth harmonics by;
  one that lets 350 to 1400 by is in the way of everything.
- Ducking makes room for the kick; without the 90 to 250 of either there is nothing to make room for.

## Balance

`studio.py render` prints the balance against nine records the user goes by (`off`, a `!` where it is too far). Dance pieces must have none
from 45 Hz to 11 kHz in their main parts; a breakdown, an intro may. dB of all the energy from 20, 45, 90, 180, 350, 700, 1.4k, 2.8k, 5.6k, 11k Hz:
`-9 -3 -8 -12 -15 -16.5 -16.5 -18.5 -19.5 -27`. (Under 45 Hz the records differ by 14 dB, by their key: a kick on G#1 has nothing there.)
Ambient is darker and has more at 90 to 700; soft over 5 k. The first round had 5 to 7 dB too much at 350 to 1.4k, 5 to 8 over 5k, 4 too little at 90.

Kick and bass share one key. A drum's TUNE is half a semitone a step: KICK CLUB at TUNE 40 is G1 +35 cents, SYN KICK CLUB at 40 G1 +10,
KICK INDUSTRIAL at 42 A1 -40; two steps a semitone. Low end mono (WIDTH, SPREAD on the bass 0); width on chords, pads, leads, hats by PAN.

## Sidechain

`{"source": "D1", "depth": 84, "threshold": 36, "attack": 1, "release": 8, "ratio": 6}`: threshold is dB + 60 (36: -24 dB), attack v + 1 ms,
release 10 v + 10 ms. The detector hears the kick after its VOL, so a quieter kick needs a lower threshold. A long driven kick holds
everything down: KICK DECAY 40 to 46 at 126 BPM leaves the bass its place. A stem's LUFS with and without tells how much it takes.

## Load

A CPU guess is printed (`load ~`): keep it at 85 or under. Heavy engines (4 to 5 bars): FM 2-OP, PARTICLE, MODAL, ADDITIVE, STRING, 6-OP FM.
Light: SPEECH, SYN KICK 1; ANALOG, NOISE, VA VCF, CHIPTUNE 2. Each voice with DRIVE is 2.7 %. An envelope that rings on keeps its voice busy.

## Traps

- `harm=` given together with a named patch or chord overrides it.
- DECAY with `exp=1` is the time to -60 dB: 26 (520 ms) is short. A stab: DECAY 26, SUSTAIN 30, RELEASE 14, linear.
- FLT MOD's `env` 50 is none, 70 is +20 of 50. VEL on the filter only darkens: play accents at 120+.
- MODAL, STRING grow louder with pitch; SWARM, PARTICLE, NOISE change level with their density.
- The first step after PLAY cannot be early.
- LUFS of a sparse stem is misleading: look at its peak.
- A level or a spectrum says nothing about taste. Never write that something was listened to: nobody here can hear.

## Found while composing the 1.7 demos

- Write a bass at octave 2 with its SUB at -1: at octave 1 the SUB lands near 24 Hz, where nothing plays it.
- SYN KICK's DRIVE leaves an offset of about 0.03: the mixer's FILTER at 51 on that track (22 Hz, high-pass) takes it.
- The CLUB bank's synths often have RANGE SHORT: `short=0` for an envelope that lasts. INDUSTRIAL and CLUB values stay unless you set them.
- SWARM as a bass varies by some 10 dB from note to note. STRING with `auto` at level 100 peaks at -4.4 dB. CHORDS through BP with resonance is
  about 20 dB too quiet; STRING MCH does that job.
- FM 2-OP with `auto`: harmonics 24 is in tune, 28 gives a minor chord with a flat ninth.
- NOISE is hardly heard unless harmonics is 100 and timbre 90 or more. A riser: LP with TIMBRE and CUTOFF rising together; a BP sweep fades as it climbs.
- A hat's SDRIVE 40 to 60 adds about 5 dB and air (as a step's lock it is called `sweep`).
- There is no portamento: SLIDE glides locks only. A 303's slide: on ANALOG, a step without a note under a held one, with a DETUNE lock and SLIDE 1
  (acid-techno/acid303.py does it), or a long note held under a short one.

## More that was found (ELECTRO)

`p.fx` returns a copy: change it and assign it back. STRING MCH sounds two octaves above its note. SEND goes in mono. KICK INDUSTRIAL has LEVEL 41 in its
bank. SPEECH peaks near -10 dB. HI-HAT with TONE 40, NOISE 0, CLEAN 100 is a cowbell one can tune. NOISE INIT through BP with a CUTOFF SLIDE is a good
riser. TERRAIN with SLIDE on TIMBRE is a growl bass.
