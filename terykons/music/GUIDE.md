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
- A synth voice peaks at -23 .. -16 dB, a kick at -10. **Turn the kick down (VOL 60 to 70), the synths stay near 100.**
- A kick's DRIVE is the main source of weight: 0 -> 60 -> 90 is -28, -19, -15.5 LUFS at the same peak or so. DECAY 60 with DRIVE 60: -16.6.
- FM basses are 5 to 8 dB louder than the analogue engines: LEADERTAPE, MOOGER LOW, SYN-BASS 2, S.BAS 27.7, MORHOL TB1; E.PIANO 1 and
  WINTRHODES too. VA VCF, ANALOG are quieter: help them with SUB (100 adds 1.5 dB and all the bottom).
- A track's DRIVE keeps its level (it fills the sound, no louder). MASTER's DRIVE does too: at 35 to 40 (MIX 80 to 100) it takes 4 to 5 dB off
  the peaks at the same loudness.
- GLUE keeps the level on an open mix only. On one already dense it takes 2 to 3 dB of loudness away and lets the attacks through (a higher crest)
  with a slow ATTACK (46 to 60); with a fast one (10 to 28) it gains a little and lowers the peaks. Measure with it at 0 first.
- So the gain is made last, by **EQ: all three bands up together** (LOW +6, MID +8, HIGH +8), after DRIVE and GLUE made the room.
  The bands do not meet: LOW is a shelf under 120 Hz, HIGH one over 7 kHz, MID a bell narrower than one expects; put MID FREQ where the mix lacks
  (66 is 1.7 kHz, 38 about 680 Hz). 50 is about 1 kHz.
- The output bends softly over -6 dB (a limiter with a knee), so it never clips hard; still keep the true peak at -3 or lower.

Aim (the 1.6 demos were all at -22 .. -23 LUFS): club -15 to -16, electro -15, hard techno -13 to -14, acid -14 to -15, ambient -19 to -21.

## Balance

Bands (dB of all the energy, from 20, 45, 90, 180, 350, 700, 1.4k, 2.8k, 5.6k, 11k Hz) a full club mix has, about:
`-11 -3 -8 -11 -13 -14 -16 -19 -20 -27`. The simulator's usual faults: too little at 90 to 350 (give the bass harmonics: DRIVE TUBE or DIRTY, a
higher filter; a chord's root at C3 to G3), a hole at 1.4 to 5 k (the clap's body, a chord's filter, noise), too much at 350 to 1.4k (pads).
Ambient is darker: more 45 to 350, soft over 5 k.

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

- Write a bass at octave 2 with its SUB in the same octave: at octave 1 the SUB lands near 24 Hz, where nothing plays it.
- SYN KICK's DRIVE leaves an offset of about 0.03: the mixer's FILTER at 51 on that track (22 Hz, high-pass) takes it.
- The CLUB bank's synths often have RANGE SHORT: `short=0` for an envelope that lasts. INDUSTRIAL and CLUB values stay unless you set them.
- SWARM as a bass varies by some 10 dB from note to note. STRING with `auto` at level 100 peaks at -4.4 dB. CHORDS through BP with resonance is
  about 20 dB too quiet; STRING MCH does that job.
- FM 2-OP with `auto`: harmonics 24 is in tune, 28 gives a minor chord with a flat ninth.
- NOISE is hardly heard unless harmonics is 100 and timbre 90 or more. A riser: LP with TIMBRE and CUTOFF rising together; a BP sweep fades as it climbs.
- A hat's SDRIVE 40 to 60 adds about 5 dB and air (as a step's lock it is called `sweep`).
- There is no portamento: SLIDE glides locks only. A 303's slide: on ANALOG, a step without a note under a held one, with a DETUNE lock and SLIDE 1
  (acid-techno/acid303.py does it), or a long note held under a short one.
