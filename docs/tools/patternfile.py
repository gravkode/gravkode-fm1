#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Terykons' patterns and songs as Python objects: read, write, compose, and play in the host simulator.

The files are the companion's (files "pattern01".."pattern16" and "song" of an FM-1 with Terykons 1.3 or later, the
same bytes as in a companion backup zip under files/). Reading a file and writing it gives the same bytes, whatever is in
it. Nothing here talks to an FM-1: only files, and the simulator as a program.

    from patternfile import Pattern, Song, Row, Fx, play

    p = Pattern(bpm=126, swing=54)                       # bpm given: the pattern's own tempo
    p.fx = Fx(hall=21, hall_time=42, echo=17, feedback=32)
    bass = p["S2"]                                       # tracks S1..S4 (synths), D1..D4 (drums)
    bass.sound("VA VCF", "CLUB")                         # a factory sound for the whole pattern
    bass.line(".5-.5..H.5-.5..8", root="C1", vel=110)    # a line of notes: see Track.line
    bass.lock_all(vol=90, send=5)                        # a knob for the whole pattern
    bass.lock(1, cutoff=70, resonance=40)                # and for one step
    bass.step[4].ratchet = 3;  bass.step[6].cond = "1:2";  bass.step[9].micro = -8
    kick = p["D1"];  kick.sound("KICK", "CLUB");  kick.hits("X...X...X...X...")
    p.save("pattern01")

    s = Song([Row(1, 4, mute="D1"), Row(1, 4), Row(2, 8)], at_end="STOP")
    s.save("song")
    play({1: p, 2: q}, song=s, seconds=60, wav="/tmp/x.wav")   # in the simulator

What to know before composing (Terykons 1.6.1, the sources beside each fact in docs/audit/storage.md):
 - Steps count from 0 here (the screen's STEP 1 is step 0); patterns count from 1, as on the screen and in the names.
 - The four synth tracks share four voices. As they come each has one: a chord on such a track plays one note (the CHORDS
   engine makes its chord from one). Own.voices = [2, 1, 1, 0] shares them otherwise, for a pattern with its own sounds.
 - A pattern has at most 512 locks, and at most 16 different step sounds are heard in it. A pattern-wide knob (lock_all)
   costs one lock.
 - Drums: hit() gives a drum its own note (36, 55, 60, 60); a drum's sound must be a drum engine.
 - Everything is 0..100 as on the knobs, unless a name is accepted ("LADDER", "1/8.", "FILL").

Command line:
    patternfile.py show FILE...                          what is in a pattern or a song
    patternfile.py check FILE...                         whether the firmware takes it, whether it comes back the same
    patternfile.py image OUT.bin 1=FILE 2=FILE song=FILE a flash image for the simulator (FM1B_FLASH=OUT.bin)
    patternfile.py extract IMAGE.bin DIR                 the patterns and the song out of such an image
    patternfile.py play OUT.wav SECONDS 1=FILE [song=FILE]    a recording from the simulator
The simulator: TERYKONS_HOST in the environment, else terykons/build/host/terykons_host of this tree.
"""
import ast
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ALL = "ALL"                                  # the step of a lock on every step of its track

# ------------------------------------------------------------------ names and ranges ---
TRACKS = ("S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4")
STEPS, NOTES, LOCKS_MAX = 64, 4, 512
# dsp/grav_plaits.h's ids, dsp/grav_plaits.cpp's names and what its three knobs do (osc: timbre, morph, harmonics)
ENGINES = (
    ("WAVESHAPE", "FOLD", "ASYMMETRY", "CURVE"), ("FM 2-OP", "INDEX", "FEEDBACK", "RATIO"),
    ("ANALOG", "SQUARE", "SAW", "DETUNE"), ("MODAL", "EXCITE", "DECAY", "MATERIAL"),
    ("GRAIN", "FORMANT", "WIDTH", "RATIO"), ("ADDITIVE", "PEAK", "SHAPE", "BUMPS"),
    ("WAVETABLE", "ROW", "COLUMN", "BANK"), ("CHORDS", "INVERSION", "WAVE", "CHORD"),
    ("SPEECH", "SPECIES", "PHONEME", "BANK"), ("SWARM", "DENSITY", "LENGTH", "RANDOM"),
    ("NOISE", "CLOCK", "RESONANCE", "FILTER"), ("PARTICLE", "DENSITY", "FILTER", "RANDOM"),
    ("STRING", "EXCITE", "DECAY", "MATERIAL"), ("KICK", "TONE", "DECAY", "-"), ("SNARE", "TONE", "DECAY", "BODY"),
    ("HI-HAT", "TONE", "DECAY", "CLEAN"), ("VA VCF", "CUTOFF", "WAVE", "RESONANCE"),
    ("PHASE DIST", "AMOUNT", "ASYMMETRY", "FREQUENCY"), ("6-OP FM 1", "BRIGHTNESS", "ENVELOPE", "PATCH"),
    ("6-OP FM 2", "BRIGHTNESS", "ENVELOPE", "PATCH"), ("6-OP FM 3", "BRIGHTNESS", "ENVELOPE", "PATCH"),
    ("TERRAIN", "RADIUS", "OFFSET", "TERRAIN"), ("STRING MCH", "CHORUS", "WAVE", "CHORD"),
    ("CHIPTUNE", "ARPEGGIO", "PULSE", "CHORD"), ("SYN KICK", "TONE", "DECAY", "-"),
    ("SYN SNARE", "TONE", "DECAY", "BODY"), ("RING HAT", "TONE", "DECAY", "-"))
ENGINE_NAMES = tuple(e[0] for e in ENGINES)
DRUM_ENGINES = (13, 14, 15, 24, 25, 26)
SYNTH_ENGINES = tuple(range(24))             # (a synth track takes the first drum models too)
DRUM_NOTE = (36, 55, 60, 60)
# preset ids: 0..3 factory (0 INIT), 4..67 the user's slots 1..64, 68 SPEECH's words, 69.. the banks, 72.. their open hats
BANKS = {"INIT": 0, "WORDS": 68, "CLUB": 69, "WARM": 70, "INDUSTRIAL": 71,
         "CLUB OPEN": 72, "WARM OPEN": 73, "INDUSTRIAL OPEN": 74}
PRESET_END = 75
# seq/seq.h SEQ_LK_*, in order
PARAMS = ("timbre", "morph", "harmonics", "tune", "shape0", "shape1", "shape2", "vol", "send", "attack", "decay",
          "release", "lfo_rate", "lfo_depth", "sound", "cutoff", "resonance", "flt_type", "env_amt", "key_track", "pan",
          "mix_filter", "mix_resonance", "sustain", "curve", "range", "click", "color", "vel", "cond", "slide")
P = {n: i for i, n in enumerate(PARAMS)}
SYNTH_ONLY = {"attack", "decay", "release", "lfo_rate", "lfo_depth", "cutoff", "resonance", "flt_type", "env_amt",
              "key_track", "sustain", "curve", "range", "vel"}
DRUM_ONLY = {"tune", "shape0", "shape1", "shape2", "click", "color"}
DRUM_ALIAS = {"tone": "timbre", "decay": "morph", "body": "harmonics", "clean": "harmonics", "punch": "shape0",
              "snappy": "shape0", "noise": "shape0", "sweep": "shape1", "drive": "shape2"}
#             (a snare's and a hat's second and third are DRIVE, LEVEL: shape1, shape2)
FLT_TYPES = ("LP", "BP", "HP", "LADDER", "ACID", "DIRTY")
CURVES, RANGES = ("LIN", "EXP"), ("LONG", "SHORT")
LK_ALL = 64
CONDS = {**{f"{5 * i}%": i for i in range(1, 20)}, "1:2": 20, "2:2": 21, "1:3": 22, "2:3": 23, "3:3": 24,
         **{f"{k + 1}:4": 25 + k for k in range(4)}, **{f"{k + 1}:8": 29 + k for k in range(8)},
         "1ST": 37, "NOT 1ST": 38, "FILL": 39, "NOT FILL": 40}
COND_NAMES = {v: k for k, v in CONDS.items()}
SPEEDS = ("1/16", "1/8", "1/4", "1/2")       # a step's length
FX_NAMES = ("hall", "hall_time", "tone", "diffuse", "mod", "echo", "echo_time", "feedback", "quality")
FX_DEFAULT = (0, 40, 55, 70, 60, 0, 7, 35, 0)
ECHO_TIMES = ("1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4", "1/2T", "1/4.", "1/2")
QUALITIES = ("DIGITAL", "VINTAGE", "CLEAN TAPE", "DIRTY TAPE")
SC_NAMES = ("source", "depth", "threshold", "attack", "release", "ratio")
SC_DEFAULT, SC_MAX = (0, 75, 30, 4, 19, 4), (8, 100, 60, 99, 99, 20)
ARP_MODES = ("OFF", "UP", "DOWN", "UP-DOWN", "RANDOM", "AS PLAYED", "CHORD")
CHR_TYPES, SUB_WAVES, SUB_OCTS = ("WARM", "TUBE", "TAPE", "DIRTY"), ("SINE", "TRIANGLE", "SQUARE"), ("-1", "-2")
LFO_DESTS = ("TIMBRE", "MORPH", "PITCH", "CUTOFF")

MAGIC, DRUM_MAGIC, SONG_MAGIC = 0x53455132, 0x44524D31, 0x31474E53
TRACK_BYTES = 4 + STEPS * 8
AT_TRACKS, AT_DRUM_MAGIC, AT_NLOCKS, AT_LOCKS, AT_SC = 8, 4136, 4140, 4144, 6192
SIZE_V018, SIZE_V067, SIZE = 4140, 6192, 6240
OWN_MAX, OWN_SIZE, SND_BYTES, MASTER_BYTES = 1696, 1645, 198, 12
FLAG_TEMPO, FLAG_FX = 1, 2


class FormatError(ValueError):
    """bytes that are no pattern or song, or values the firmware would refuse"""


def _pick(value, names, what):
    """a value as a number or one of its names -> the number"""
    if isinstance(value, str):
        key = value.strip().upper()
        for i, n in enumerate(names):
            if n.upper() == key:
                return i
        raise FormatError(f"{what}: {value!r} is none of {', '.join(names)}")
    return int(value)


def _range(v, lo, hi, what):
    if not lo <= v <= hi:
        raise FormatError(f"{what}: {v} is not in {lo}..{hi}")
    return v


def engine_id(e):
    """an engine's id from its name on the screen ("VA VCF", "KICK") or its id"""
    return _range(_pick(e, ENGINE_NAMES, "engine"), 0, len(ENGINES) - 1, "engine")


def note(n):
    """a MIDI note from a name ("C3", "F#2", "Bb4"; C4 is 60, as on the screen) or a number"""
    if isinstance(n, str):
        m = re.fullmatch(r"([A-Ga-g])([#b]?)(-?\d+)", n.strip())
        if not m:
            raise FormatError(f"no note {n!r}")
        n = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[m[1].upper()] + \
            {"": 0, "#": 1, "b": -1}[m[2]] + 12 * (int(m[3]) + 1)
    return _range(int(n), 0, 127, "note")


def note_name(n):
    return ("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")[n % 12] + str(n // 12 - 1)


def notes(v):
    """"C3 Eb3 G3", "C3", 60 or a list of them -> MIDI notes"""
    if isinstance(v, str):
        v = v.replace(",", " ").split()
    elif isinstance(v, int):
        v = [v]
    v = [note(x) for x in v]
    if not 1 <= len(v) <= NOTES:
        raise FormatError(f"a step has 1..{NOTES} notes, not {len(v)}")
    return v


def track_id(t):
    return _range(_pick(t, TRACKS, "track"), 0, 7, "track")


# ------------------------------------------------------------------ a pattern ---
class Step:
    """a step of a track: on, notes (1..4 MIDI notes), vel (1..127), len (1..64 steps; it ends an eighth of a step early);
    and of its own locks cond, micro, ratchet, slide. A step that is off keeps its notes (the screen's do too)."""

    def __init__(self, track, index, raw):
        self._t, self.index = track, index
        self.on, self._n = raw[0], raw[1]
        self._note = list(raw[2:6])          # (all four: those past the chord come back as they were)
        self.vel, self.len = raw[6], raw[7]

    @property
    def notes(self):
        return self._note[:self._n]

    @notes.setter
    def notes(self, v):
        v = notes(v)
        self._n = len(v)
        self._note[:len(v)] = v

    def _raw(self):
        return bytes((self.on, self._n, *self._note, self.vel, self.len))

    # -- its own two locks: COND's value and MICRO, SLIDE's value and RATCHET (each pair one lock of the 512)
    def _own(self, name, half, value=None):
        locks, key = self._t.pattern.locks, (self._t.index, self.index, name)
        pair = list(locks.get(key, (0, 0)))
        if value is None:
            return pair[half]
        pair[half] = value
        if any(pair):
            locks[key] = tuple(pair)
        else:
            locks.pop(key, None)

    @property
    def cond(self):
        """when it plays: "5%".."95%", "1:2".."8:8", "1ST", "NOT 1ST", "FILL", "NOT FILL"; None always"""
        v = self._own("cond", 0)
        return COND_NAMES.get(v, v) if v else None

    @cond.setter
    def cond(self, v):
        if v is None:
            v = 0
        elif isinstance(v, str):
            if v.strip().upper() not in CONDS:
                raise FormatError(f"cond: {v!r} is none of {', '.join(CONDS)}")
            v = CONDS[v.strip().upper()]
        self._own("cond", 0, _range(int(v), 0, 40, "cond"))

    @property
    def micro(self):
        """its place, -50..50 hundredths of a 16th from the grid"""
        v = self._own("cond", 1)
        return v - 51 if 1 <= v <= 101 else 0

    @micro.setter
    def micro(self, v):
        self._own("cond", 1, _range(int(v), -50, 50, "micro") + 51 if v else 0)

    @property
    def slide(self):
        """its locks reached gliding, over 1..64 steps; 0 at once"""
        return self._own("slide", 0)

    @slide.setter
    def slide(self, v):
        self._own("slide", 0, _range(int(v), 0, 64, "slide"))

    @property
    def ratchet(self):
        """times it plays within its step, 1..8"""
        return min(max(self._own("slide", 1), 1), 8)

    @ratchet.setter
    def ratchet(self, v):
        v = _range(int(v), 1, 8, "ratchet")
        self._own("slide", 1, v if v > 1 else 0)

    @property
    def locks(self):
        """its locks but those: {name: value}"""
        return self._t.locks(self.index)

    def __repr__(self):
        return (f"<{self._t.name} step {self.index} {'on ' if self.on else 'off'} "
                f"{' '.join(note_name(n) for n in self.notes)} vel {self.vel} len {self.len}>")


class Track:
    """a track of a pattern: length (1..64 steps), swing (0: the pattern's, or 50..75), speed ("1/16", "1/8", "1/4",
    "1/2": a step), sidechain, step[0..63], and what fills them"""

    def __init__(self, pattern, index, raw):
        self.pattern, self.index, self.name = pattern, index, TRACKS[index]
        self.length, self.swing = raw[0], raw[1]
        self.step = [Step(self, i, raw[4 + 8 * i:12 + 8 * i]) for i in range(STEPS)]

    @property
    def drum(self):
        return self.index >= 4

    def _raw(self, fx):
        return bytes((self.length, self.swing)) + fx + b"".join(s._raw() for s in self.step)

    @property
    def speed(self):
        return SPEEDS[self.pattern.speed_bits >> 2 * self.index & 3]

    @speed.setter
    def speed(self, v):
        v, at = _range(_pick(v, SPEEDS, "speed"), 0, 3, "speed"), 2 * self.index
        self.pattern.speed_bits = self.pattern.speed_bits & ~(3 << at) | v << at

    @property
    def sidechain(self):
        """who ducks it and how: {"source": "D1" or None, "depth", "threshold", "attack", "release", "ratio"}; set with
        a dict of those to change: p["S1"].sidechain = {"source": "D1", "depth": 60}"""
        v = dict(zip(SC_NAMES, self.pattern.sc[self.index]))
        v["source"] = TRACKS[v["source"] - 1] if 1 <= v["source"] <= 8 else None
        return v

    @sidechain.setter
    def sidechain(self, v):
        now = dict(zip(SC_NAMES, self.pattern.sc[self.index] if v else SC_DEFAULT))
        for k, x in (v or {}).items():
            if k not in now:
                raise FormatError(f"sidechain: no {k!r} (one of {', '.join(SC_NAMES)})")
            now[k] = (0 if x is None else track_id(x) + 1) if k == "source" else int(x)
        for (k, x), top in zip(now.items(), SC_MAX):
            _range(x, 1 if k == "ratio" else 0, top, f"sidechain {k}")
        self.pattern.sc[self.index] = tuple(now.values())

    # -- notes
    def play(self, step, what, vel=100, len=1, **locks):
        """a note or a chord on a step, with its locks (and cond=, micro=, ratchet=, slide=) -> the step"""
        s = self.step[step]
        s.on, s.notes = 1, what
        s.vel, s.len = _range(int(vel), 1, 127, "vel"), _range(int(len), 1, 64, "len")
        if locks:
            self.lock(step, **locks)
        return s

    def hit(self, step, vel=100, **locks):
        """a drum's step, on the drum's own note"""
        return self.play(step, DRUM_NOTE[self.index - 4] if self.drum else 60, vel, 1, **locks)

    def line(self, text, root="C3", vel=100, at=0):
        """notes a character a step, as the demos are written: '.' none, '-' the note before held on, '0'..'9' and
        'A'..'Z' that many semitones above root. Spaces and '|' are ignored. From step 0 it sets the track's length"""
        root, last, text = note(root), None, re.sub(r"[\s|]", "", text)
        for i, c in enumerate(text, at):
            if c == "-" and last is not None:
                self.step[last].len += 1
            elif c not in ".-":
                self.play(i, root + int(c, 36), vel)
                last = i
        if not at:
            self.length = _range(len(text), 1, STEPS, "length")
        return self

    def hits(self, text, loud=120, soft=85, ghost=50, at=0):
        """hits a character a step, as the demos': 'X' loud, 'x' soft, 'o' ghost, '.' none"""
        text = re.sub(r"[\s|]", "", text)
        for i, c in enumerate(text, at):
            if c != ".":
                self.hit(i, {"X": loud, "x": soft, "o": ghost}[c])
        if not at:
            self.length = _range(len(text), 1, STEPS, "length")
        return self

    def on(self):
        """its steps that play, those within its length"""
        return [s for s in self.step[:self.length] if s.on]

    def clear(self):
        """no steps, no locks (its length, swing, speed stay)"""
        for s in self.step:
            s.on, s._n, s._note, s.vel, s.len = 0, 1, [60, 0, 0, 0], 100, 1
        for k in [k for k in self.pattern.locks if k[0] == self.index]:
            del self.pattern.locks[k]

    # -- locks
    def _param(self, name):
        n = name.lower()
        n = DRUM_ALIAS.get(n, n) if self.drum else n
        if n not in P:
            raise FormatError(f"no lock {name!r}: {', '.join(PARAMS)}; on a drum also {', '.join(DRUM_ALIAS)}")
        if n in (SYNTH_ONLY if self.drum else DRUM_ONLY):
            raise FormatError(f"{name!r} is no knob of {self.name}")
        return n

    def lock(self, step, **values):
        """a step's own values of the track's knobs, from it until the track's next step that plays or locks:
        lock(4, cutoff=30, flt_type="ACID", sound=("VA VCF", "CLUB")). None takes a lock away. step ALL: the pattern's"""
        if step != ALL:
            _range(step, 0, STEPS - 1, "step")
        for name, v in values.items():
            if name in ("cond", "micro", "ratchet", "slide"):
                if step == ALL:
                    raise FormatError(f"{name}: a step's alone")
                setattr(self.step[step], name, v)
                continue
            n = self._param(name)
            key = (self.index, step, n)
            if v is None:
                self.pattern.locks.pop(key, None)
            elif n == "sound":
                self.sound(*(v if isinstance(v, (tuple, list)) else (v,)), step=step)
            else:
                top, v = 100, (_pick(v, {"flt_type": FLT_TYPES, "curve": CURVES, "range": RANGES}.get(n, ()), n))
                top = {"flt_type": 5, "curve": 1, "range": 1}.get(n, top)
                self.pattern.locks[key] = (_range(v, 0, top, n), 0)
        return self

    def lock_all(self, **values):
        """the pattern's own values of the track's knobs: one lock each, a step's own over it"""
        return self.lock(ALL, **values)

    def ramp(self, name, a, b, first=0, last=None):
        """a knob from a to b over the track's playing steps first..last (counted among those that play): automation"""
        steps = self.on()[first:None if last is None else last + 1]
        for k, s in enumerate(steps):
            self.lock(s.index, **{name: round(a + (b - a) * k / max(len(steps) - 1, 1))})
        return self

    def sound(self, engine, preset="CLUB", step=ALL):
        """a factory or a user's sound for the whole pattern (or from one step): engine by its name, preset by its bank
        ("CLUB", "WARM", "INDUSTRIAL", a hat's "CLUB OPEN" .., "INIT") or its id: 0..3 the engine's four, 4..67 the user's
        slots 1..64 (user_preset(n)): those are the FM-1's own, another one's may hold another sound or none"""
        e = engine_id(engine)
        if e not in (DRUM_ENGINES if self.drum else SYNTH_ENGINES):
            raise FormatError(f"{ENGINE_NAMES[e]} is no engine of {self.name}")
        i = BANKS.get(preset.upper()) if isinstance(preset, str) else int(preset)
        if i is None:
            raise FormatError(f"preset {preset!r}: {', '.join(BANKS)} or 0..{PRESET_END - 1}")
        _range(i, 0, PRESET_END - 1, "preset")
        if (i == 68 and e != 8) or (i >= 72 and e not in (15, 26)):
            raise FormatError(f"{ENGINE_NAMES[e]} has no preset {preset!r}")
        if step != ALL:
            _range(step, 0, STEPS - 1, "step")
        self.pattern.locks[(self.index, step, "sound")] = (i, e)
        return self

    def locks(self, step):
        """{name: value} of a step (or ALL) but its cond, micro, slide, ratchet; a sound's (engine name, preset id)"""
        out = {}
        for (t, s, n), (v, x) in self.pattern.locks.items():
            if t == self.index and s == step and n not in ("cond", "slide"):
                out[n] = (ENGINE_NAMES[x] if x < len(ENGINES) else x, v) if n == "sound" else v
        return out


def user_preset(slot):
    """the preset id of a user's slot 1..64"""
    return _range(slot, 1, 64, "slot") + 3


class Fx:
    """a pattern's own effect: hall, hall_time, tone, diffuse, mod, echo, feedback 0..100, echo_time a note value
    (ECHO_TIMES: "1/8."), quality ("DIGITAL", "VINTAGE", "CLEAN TAPE", "DIRTY TAPE")"""

    def __init__(self, **v):
        self.__dict__.update(zip(FX_NAMES, FX_DEFAULT))
        for k, x in v.items():
            setattr(self, k, x)

    def __setattr__(self, k, x):
        if k not in FX_NAMES:
            raise FormatError(f"no effect value {k!r}: {', '.join(FX_NAMES)}")
        names, top = {"echo_time": (ECHO_TIMES, 11), "quality": (QUALITIES, 3)}.get(k, ((), 100))
        self.__dict__[k] = _range(_pick(x, names, k), 0, top, k)

    def _raw(self):
        return bytes(self.__dict__[k] for k in FX_NAMES)

    def __repr__(self):
        d = dict(self.__dict__, echo_time=ECHO_TIMES[self.echo_time], quality=QUALITIES[self.quality])
        return "Fx(" + ", ".join(f"{k}={v!r}" for k, v in d.items()) + ")"


class Pattern:
    """a pattern: bpm (30..300), own_tempo, swing (50..75), fx (its own effect, None the song's), own (its own sounds and
    mixer: an Own, None the song's), tracks p["S1"]..p["D4"], locks {(track 0..7, step or ALL, name): (value, second byte)}.
    Pattern(bpm=126) has its own tempo; Pattern() goes at the song's."""

    def __init__(self, bpm=None, swing=50, fx=None, own=None):
        b = bytearray(SIZE)
        struct.pack_into("<IHBB", b, 0, MAGIC, 120, 50, 0)
        for t in range(8):
            at = AT_TRACKS + t * TRACK_BYTES
            b[at] = 16
            for i in range(STEPS):
                b[at + 4 + 8 * i:at + 12 + 8 * i] = bytes((0, 1, 60, 0, 0, 0, 100, 1))
            b[AT_SC + 6 * t:AT_SC + 6 * t + 6] = bytes(SC_DEFAULT)
        struct.pack_into("<I", b, AT_DRUM_MAGIC, DRUM_MAGIC)
        self._read(bytes(b))
        if bpm is not None:
            self.bpm, self.own_tempo = bpm, True
        self.swing, self.fx, self.own = swing, fx, own

    # -- reading
    @classmethod
    def parse(cls, data):
        """a pattern from a file's bytes: 6240 with 0..1696 of its own after it, or as 0.35 (6192), 0.18 (4140) saved it"""
        p = cls.__new__(cls)
        p._read(bytes(data))
        return p

    @classmethod
    def load(cls, path):
        return cls.parse(Path(path).read_bytes())

    def _read(self, d):
        if len(d) not in (SIZE_V018, SIZE_V067) and not SIZE <= len(d) <= SIZE + OWN_MAX:
            raise FormatError(f"{len(d)} bytes: no pattern")
        magic, self.bpm, self.swing, self.flags = struct.unpack_from("<IHBB", d)
        if magic != MAGIC or struct.unpack_from("<I", d, AT_DRUM_MAGIC)[0] != DRUM_MAGIC:
            raise FormatError("no pattern: its marks (SEQ2, DRM1) are not there")
        self._size, own = min(len(d), SIZE), d[SIZE:]
        self.tracks, self._fx = [], bytearray()
        for t in range(8):
            raw = d[AT_TRACKS + t * TRACK_BYTES:AT_TRACKS + (t + 1) * TRACK_BYTES]
            self.tracks.append(Track(self, t, raw))
            self._fx += raw[2:4]
        self.locks, self.speed_bits, self._spare = {}, 0, b""
        self.sc = [SC_DEFAULT] * 8
        if self._size >= SIZE_V067:
            n, self.speed_bits = struct.unpack_from("<HH", d, AT_NLOCKS)
            if n > LOCKS_MAX:
                raise FormatError(f"{n} locks: {LOCKS_MAX} at most")
            was = -1
            for i in range(n):
                key, v, x = struct.unpack_from("<HBB", d, AT_LOCKS + 4 * i)
                if key <= was:
                    raise FormatError("its locks are out of order")
                was = key
                q, t, s = (key & 15) | (key >> 13) << 4, key >> 10 & 7, key >> 4 & 63
                if q >= LK_ALL:
                    q, s = q - LK_ALL, ALL if s == 0 else None
                if q >= len(PARAMS) or s is None or (s == ALL and PARAMS[q] in ("cond", "slide")) or v > 100:
                    raise FormatError(f"lock {i}: key {key:#06x}, value {v}: none this Terykons knows")
                self.locks[(t, s, PARAMS[q])] = (v, x)
            self._spare = d[AT_LOCKS + 4 * n:AT_SC]          # (what the firmware left past its last lock)
        if self._size >= SIZE:
            self.sc = [tuple(d[AT_SC + 6 * t:AT_SC + 6 * t + 6]) for t in range(8)]
        self.own, self._own_raw = None, b""
        if own:
            try:
                self.own = Own.parse(own)
            except FormatError:              # (another version's: kept as it is)
                self._own_raw = own

    # -- writing
    def to_bytes(self, check=True):
        """the file's bytes; check: only what the firmware takes (a FormatError says what it would not)"""
        if check:
            self.check()
        size = self._size
        if size < SIZE_V067 and (self.locks or self.speed_bits):
            size = SIZE_V067
        if size < SIZE and (self.own or any(tuple(s) != SC_DEFAULT for s in self.sc)):
            size = SIZE
        b = bytearray(struct.pack("<IHBB", MAGIC, self.bpm, self.swing, self.flags))
        for t, k in enumerate(self.tracks):
            b += k._raw(bytes(self._fx[2 * t:2 * t + 2]))
        b += struct.pack("<I", DRUM_MAGIC)
        if size >= SIZE_V067:
            b += struct.pack("<HH", len(self.locks), self.speed_bits)
            for (t, s, n), (v, x) in sorted(self.locks.items(), key=lambda kv: self._key(*kv[0])):
                b += struct.pack("<HBB", self._key(t, s, n), v, x)
            room = AT_SC - len(b)
            b += self._spare[-room:].rjust(room, b"\0") if room else b""
        if size >= SIZE:
            b += b"".join(bytes(s) for s in self.sc)
            b += self.own.to_bytes() if self.own else self._own_raw
        return bytes(b)

    @staticmethod
    def _key(t, s, n):
        q = P[n] + (LK_ALL if s == ALL else 0)
        return (q >> 4) << 13 | t << 10 | (0 if s == ALL else s) << 4 | q & 15

    def save(self, path):
        Path(path).write_bytes(self.to_bytes())

    def copy(self):
        """another pattern, the same (a variation starts here)"""
        return Pattern.parse(self.to_bytes(check=False))

    # -- its parts
    def __getitem__(self, t):
        return self.tracks[track_id(t)]

    @property
    def own_tempo(self):
        return bool(self.flags & FLAG_TEMPO)

    @own_tempo.setter
    def own_tempo(self, on):
        self.flags = self.flags | FLAG_TEMPO if on else self.flags & ~FLAG_TEMPO

    @property
    def fx(self):
        """its own effect: an Fx to read; to change it, set it: p.fx = Fx(...), or f = p.fx; f.hall = 30; p.fx = f"""
        if not self.flags & FLAG_FX:
            return None
        f = Fx()
        f.__dict__.update(zip(FX_NAMES, self._fx))
        return f

    @fx.setter
    def fx(self, f):
        if f is None:
            self.flags &= ~FLAG_FX
        else:
            self.flags |= FLAG_FX
            self._fx[:9] = (f if isinstance(f, Fx) else Fx(**f))._raw()

    def check(self):
        """a FormatError for what the firmware refuses (seq_valid, seq_locks_valid, pown_ok) or plays otherwise"""
        _range(self.bpm, 30, 300, "bpm")
        _range(self.swing, 50, 75, "swing")
        for k in self.tracks:
            _range(k.length, 1, STEPS, f"{k.name} length")
            if k.swing:
                _range(k.swing, 50, 75, f"{k.name} swing")
            for s in k.step:
                w = f"{k.name} step {s.index}"
                _range(s.on, 0, 1, f"{w} on")
                _range(s._n, 1, NOTES, f"{w} notes")
                _range(s.vel, 1, 127, f"{w} vel")
                _range(s.len, 1, STEPS, f"{w} len")
                for n in s.notes:
                    _range(n, 0, 127, f"{w} note")
        if len(self.locks) > LOCKS_MAX:
            raise FormatError(f"{len(self.locks)} locks: a pattern holds {LOCKS_MAX}")
        sounds = {(x, v, t >= 4) for (t, s, n), (v, x) in self.locks.items() if n == "sound"}
        if len(sounds) > 16:
            raise FormatError(f"{len(sounds)} different step sounds: 16 are heard, the others play the track's own")
        if self.own:
            self.own.check()

    def length(self):
        """its length in 16ths: its longest track with a step on (seq_length); an empty one 16"""
        return max((k.length << (self.speed_bits >> 2 * k.index & 3) for k in self.tracks if k.on()), default=16)

    def bars(self):
        return self.length() / 16

    def seconds(self, bpm=None):
        return self.length() * 15 / (bpm or self.bpm)

    def user_presets(self):
        """the user's preset slots (1..64) it plays: its sounds are wrong on an FM-1 with others there"""
        return sorted({v - 3 for (_, _, n), (v, _) in self.locks.items() if n == "sound" and 4 <= v <= 67})

    def describe(self):
        out = [f"{self.bars():g} bars, {self.bpm} BPM ({'its own' if self.own_tempo else 'the song goes at its own'}), "
               f"swing {self.swing}, {len(self.locks)} locks" + (f", {self.fx}" if self.fx else "")]
        for k in self.tracks:
            n = len(k.on())
            if n or k.locks(ALL):
                sc = k.sidechain["source"]
                out.append(f"  {k.name}: {n} notes in {k.length} steps of {k.speed}"
                           + (f", swing {k.swing}" if k.swing else "") + (f", ducked by {sc}" if sc else "")
                           + "".join(f", {a} {b}" for a, b in sorted(k.locks(ALL).items())))
        if self.own:
            out.append(f"  {self.own}")
        elif self._own_raw:
            out.append(f"  {len(self._own_raw)} bytes of its own of a version not known here (kept)")
        return "\n".join(out)


# ------------------------------------------------------------------ its own sounds and mixer ---
CTL_BYTES = 164


class Sound:
    """a track's sound, whole, for Own: engine, osc [timbre, morph, harmonics] and
    a synth's: lfo [rate, depth, dest], env [attack, decay, release, sustain, curve, range],
      flt [cutoff, resonance, type 0 LP 1 BP 2 HP, env amt (50 none), key track], vel,
      chr [drive, type, drift, sub level, wave, octave, unison (0..3: 1..4 voices), detune, spread, filter model
      (0 none, 1 LADDER, 2 ACID, 3 DIRTY; with type 0)] (15 bytes, the rest 0);
    a drum's: tune, shape [3];
    controls: tune (50), level (100), aux, flags, accent (100), arp [3], extra [156] (255 AUTO): its engine's own pages.
    factory(engine, bank) starts from a factory one."""

    def __init__(self, engine="VA VCF", osc=(65, 50, 75), drum=False):
        self.engine, self.osc = engine_id(engine), list(osc)
        self.drum = drum or self.engine >= 24
        self.lfo, self.env, self.flt = [50, 0, 0], [10, 50, 30, 70, 0, 0], [100, 0, 0, 50, 0]
        self.vel, self.chr = 0, [0] * 15
        self.controls = bytearray((50, 100, 0, 0, 100, 0, 0, 0)) + b"\xFF" * 156
        if self.drum:
            self.lfo, self.env, self.flt = [50, 0, 0], [50, 50, 50, 0, 0, 0], [0] * 5

    @classmethod
    def parse(cls, d, drum):
        s = cls.__new__(cls)
        s.engine, s.drum = d[0], drum
        s.osc, s.lfo, s.env, s.flt = list(d[1:4]), list(d[4:7]), list(d[7:13]), list(d[13:18])
        s.vel, s.chr, s.controls = d[18], list(d[19:34]), bytearray(d[34:SND_BYTES])
        return s

    @classmethod
    def from_preset(cls, d):
        """from a preset file (the companion's "preset01".., 216 bytes; an older one's 184, 192, 200)"""
        d = bytes(d) + b"\xFF" * (216 - len(d))
        s = cls(d[0], d[1:4], drum=bool(d[19]))
        s.controls = bytearray(d[20:184])
        if s.drum:
            s.lfo, s.env = [d[4], 0, 0], [*d[5:8], 0, 0, 0]
            return s
        if d[184] == 0xA5:
            s.lfo, s.env[:3] = list(d[185:188]), list(d[188:191])
        if d[192] == 0x5A:
            s.flt = list(d[193:198])
            if d[184] == 0xA5:
                s.env[3:] = [d[198] - 1 if 1 <= d[198] <= 101 else 70, d[199] & 1, d[199] >> 1 & 1]
                s.vel = (d[199] >> 2) * 2 if d[199] >> 2 <= 50 else 0
        if d[200] == 0xC4:
            s.chr = list(d[201:216])
        return s

    @property
    def tune(self):
        return self.lfo[0] if self.drum else self.controls[0]

    @tune.setter
    def tune(self, v):
        if self.drum:
            self.lfo[0] = _range(int(v), 0, 100, "tune")
        else:
            self.controls[0] = _range(int(v), 0, 100, "tune")

    @property
    def shape(self):
        return self.env[:3]

    @shape.setter
    def shape(self, v):
        self.env[:3] = list(v)

    def arp(self, mode="OFF", octaves=1, hold=False, rate="1/16", gate=50):
        """a synth sound's arpeggiator"""
        self.controls[5] = _pick(mode, ARP_MODES, "arp") | (_range(octaves, 1, 4, "octaves") - 1) << 3 | bool(hold) << 5
        self.controls[6] = _pick(rate, ECHO_TIMES, "rate") + 1
        self.controls[7] = _range(gate, 5, 100, "gate")
        return self

    def to_bytes(self):
        return bytes((self.engine, *self.osc, *self.lfo, *self.env, *self.flt, self.vel, *self.chr)) + bytes(self.controls)

    def check(self, what="sound"):
        if self.engine not in (DRUM_ENGINES if self.drum else SYNTH_ENGINES):
            raise FormatError(f"{what}: engine {self.engine}")
        for n, v in (("osc", self.osc), ("lfo", self.lfo[:2]), ("env", self.env[:4]), ("flt", self.flt), ("chr", self.chr),
                     ("controls", self.controls[:3]), ("accent", self.controls[4:5]), ("vel", [self.vel])):
            for x in v:
                _range(x, 0, 100, f"{what} {n}")
        for n, v, top in (("lfo dest", self.lfo[2], 101), ("curve", self.env[4], 1), ("range", self.env[5], 1),
                          ("filter type", self.flt[2], 2), ("drive type", self.chr[1], 3), ("sub wave", self.chr[4], 2),
                          ("sub octave", self.chr[5], 1), ("unison", self.chr[6], 3), ("filter model", self.chr[9], 3)):
            _range(v, 0, top, f"{what} {n}")
        if len(self.to_bytes()) != SND_BYTES:
            raise FormatError(f"{what}: a list of another length")

    def __eq__(self, o):
        return isinstance(o, Sound) and self.to_bytes() == o.to_bytes()

    def __repr__(self):
        return f"<{'drum' if self.drum else 'synth'} sound {ENGINE_NAMES[self.engine]} osc {self.osc}>"


_banks = None


def factory(engine, bank="CLUB", drum=False):
    """a factory bank's sound (terykons/presets/three.h) as a Sound, to change and put into Own. drum=True for a drum
    track's KICK, SNARE, HI-HAT (a synth track's are other sounds)"""
    global _banks
    if _banks is None:
        text = re.sub(r"/\*.*?\*/", "", (ROOT / "terykons/presets/three.h").read_text(), flags=re.S)
        text = text[text.index("= {") + 2:].rstrip().rstrip(";")
        _banks = ast.literal_eval(text.replace("{", "[").replace("}", "]"))
    e, b = engine_id(engine), BANKS[bank.upper()] - 69
    drum = drum or e >= 24 or b >= 3
    rows = _banks[b % 3][30:32] if b >= 3 else _banks[b][24:30] if drum else _banks[b][:24]
    for r in rows:
        if r[0] == e and bool(r[5]) == drum:
            c = r[6]
            d = bytes((r[0], *r[1], r[2], *r[3])) + r[4].encode().ljust(11, b"\0") + bytes((r[5],)) + \
                bytes((*c[:5], *c[5], *c[6])).ljust(CTL_BYTES, b"\0") + \
                bytes((r[7], *r[8], *r[9], r[10], r[11], *r[12], r[13], r[14]))
            d += bytes((r[15], *r[16])) if len(r) > 16 else b""
            return Sound.from_preset(d.ljust(216, b"\0"))
    raise FormatError(f"{ENGINE_NAMES[e]} has no sound in {bank}")


class Mix:
    """a track's mixer: vol, send, pan (50 the middle), filter (50 off; under it LP, over it HP), resonance, width (a
    synth track's)"""

    def __init__(self, vol=100, send=0, pan=50, filter=50, resonance=0, width=0):
        self.vol, self.send, self.pan, self.filter, self.resonance, self.width = vol, send, pan, filter, resonance, width

    def __repr__(self):
        return "Mix(" + ", ".join(f"{k}={v}" for k, v in self.__dict__.items()) + ")"


class Master:
    """(1.7) FX's MASTER, GLUE and EQ pages. attack, release, freq as the knobs' 0..100 (release 100: AUTO); low, mid, high
    in dB, -12..+12 by halves. As it comes: off and flat."""
    REST = dict(drive=0, warmth=40, blend=75, glue=0, attack=81, release=100, mix=100, low=0.0, mid=0.0, high=0.0, freq=50, gain=0.0)

    def __init__(self, **k):
        if set(k) - set(self.REST):
            raise FormatError(f"master: no {', '.join(set(k) - set(self.REST))}")
        self.__dict__.update({**self.REST, **k})

    @classmethod
    def parse(cls, d):
        k = dict(zip(cls.REST, d))
        return cls(**{**k, **{b: k[b] / 2 - 12 for b in ("low", "mid", "high")}, "gain": k["gain"] / 2})

    def to_bytes(self):
        return bytes(round((getattr(self, k) + 12) * 2) if k in ("low", "mid", "high") else round(2 * self.gain) if k == "gain" else getattr(self, k)
                     for k in self.REST)

    def check(self):
        for k in self.REST:
            v = getattr(self, k)
            if k in ("low", "mid", "high"):
                if not -12 <= v <= 12 or v * 2 % 1:
                    raise FormatError(f"master {k} {v}: -12..+12 dB by halves")
            elif k == "gain":
                if not 0 <= v <= 12 or v * 2 % 1:
                    raise FormatError(f"master gain {v}: 0..+12 dB by halves")
            else:
                _range(v, 0, 100, f"master {k}")

    def __repr__(self):
        return "Master(" + ", ".join(f"{k}={getattr(self, k)}" for k in self.REST if getattr(self, k) != self.REST[k]) + ")"


class Own:
    """a pattern's own sounds and mixer (HOME's PATTERN page: SOUND, MIXER THIS PATTERN'S), 1645 bytes more in its file;
    (1.7) its own MASTER, GLUE and EQ (EFFECT's +MASTER), 12 more, which 1.3 .. 1.6 leave alone.
    Own(sounds=[8 Sound], voices=[1, 1, 1, 1]), Own(mixer=[8 Mix]), Own(master=Master(...)), one or more of them. Read back:
    None where not its own.
    preset, edited: the names its sounds are shown with (-1: CUSTOM)."""

    def __init__(self, sounds=None, voices=(1, 1, 1, 1), mixer=None, preset=(-1,) * 8, edited=0, master=None):
        self.version, self._rsv, self._tail, self.master = 1, b"\0\0", b"", master
        self.sounds, self.mixer, self.voices = sounds, mixer, list(voices)
        self.preset, self.edited = list(preset), edited
        self._head, self._body = bytes(self.voices) + b"\0" * 44, b"\0" * (8 * SND_BYTES)

    @classmethod
    def parse(cls, d):
        if len(d) < OWN_SIZE or not d[0] or not (d[1] & 3 or d[2] & 4 and len(d) >= OWN_SIZE + MASTER_BYTES):
            raise FormatError("no own part")
        o = cls()
        o.version, o._parts_rest, o._rsv = d[0], d[1] & ~3, d[2:4]
        o._head, o._body, o._tail = d[4:52], d[52:52 + 8 * SND_BYTES], d[OWN_SIZE:]
        if d[2] & 4 and len(o._tail) >= MASTER_BYTES:
            o.master, o._tail = Master.parse(o._tail), o._tail[MASTER_BYTES:]
        elif len(o._tail) >= MASTER_BYTES:         # (its place is there, whatever it holds: kept)
            o._master, o._tail = o._tail[:MASTER_BYTES], o._tail[MASTER_BYTES:]
        at = 52 + 8 * SND_BYTES
        o.preset, o.edited = list(struct.unpack_from("8b", d, at)), d[at + 8]
        o.voices = list(d[4:8])
        if d[1] & 1:
            o.sounds = [Sound.parse(d[52 + t * SND_BYTES:52 + (t + 1) * SND_BYTES], t >= 4) for t in range(8)]
        if d[1] & 2:
            v = [d[8 + 8 * i:16 + 8 * i] for i in range(5)]
            o.mixer = [Mix(*(v[i][t] for i in range(5)), d[48 + t] if t < 4 else 0) for t in range(8)]
        return o

    _parts_rest, _master = 0, b""

    def to_bytes(self):
        head = bytearray(self._head)
        if self.sounds:
            head[:4] = bytes(self.voices)
        if self.mixer:
            for t, m in enumerate(self.mixer):
                for i, k in enumerate(("vol", "send", "pan", "filter", "resonance")):
                    head[4 + 8 * i + t] = getattr(m, k)
                if t < 4:
                    head[44 + t] = m.width
        body = b"".join(s.to_bytes() for s in self.sounds) if self.sounds else self._body
        parts = (1 if self.sounds else 0) | (2 if self.mixer else 0) | self._parts_rest
        more = bytes((self._rsv[0] & ~4 | (4 if self.master else 0), self._rsv[1]))
        master = self.master.to_bytes() if self.master else self._master or (b"\0" * MASTER_BYTES if self._tail else b"")
        return bytes((self.version, parts)) + more + bytes(head) + body + struct.pack("8bB", *self.preset, self.edited) + \
            master + self._tail

    def check(self):
        if not self.sounds and not self.mixer and not self.master:
            raise FormatError("own: neither sounds, nor a mixer, nor a master")
        if self.master:
            self.master.check()
        if self.sounds:
            if len(self.sounds) != 8 or len(self.voices) != 4:
                raise FormatError("own: eight sounds, four voice counts")
            for v in self.voices:
                _range(v, 0, 4, "voices")
            if sum(self.voices) > 4:
                raise FormatError(f"voices {self.voices}: four in all")
            for t, s in enumerate(self.sounds):
                if s.drum != (t >= 4):
                    raise FormatError(f"{TRACKS[t]}: a {'synth' if t >= 4 else 'drum'} sound")
                s.check(f"{TRACKS[t]} sound")
        for t, m in enumerate(self.mixer or ()):
            for k, v in m.__dict__.items():
                _range(v, 0, 100, f"{TRACKS[t]} {k}")

    def __repr__(self):
        return "Own: " + ", ".join(([f"sounds {[ENGINE_NAMES[s.engine] for s in self.sounds]}, voices {self.voices}"]
                                    if self.sounds else []) + (["a mixer"] if self.mixer else []) + ([repr(self.master)] if self.master else []))


# ------------------------------------------------------------------ a song ---
class Row:
    """a row of a song: a pattern (1..16), played repeats times (1..32), the tracks muted in it ("D1 D2", a list, or 0)"""

    def __init__(self, pattern, repeats=1, mute=0):
        self.pattern, self.repeats, self.mute = pattern, repeats, mute

    @property
    def mute(self):
        return [TRACKS[t] for t in range(8) if self._mute >> t & 1]

    @mute.setter
    def mute(self, v):
        if isinstance(v, str):
            v = v.replace(",", " ").split()
        self._mute = v if isinstance(v, int) else sum(1 << t for t in {track_id(x) for x in v})

    def __repr__(self):
        return f"Row({self.pattern}, {self.repeats}" + (f", mute={' '.join(self.mute)!r})" if self._mute else ")")


class Song:
    """the song (an FM-1 has one): rows (0..64 Row), at_end "LOOP" or "STOP\""""

    def __init__(self, rows=(), at_end="LOOP"):
        self.rows, self.at_end, self._rsv, self._spare = list(rows), at_end, b"\0\0", b""

    @classmethod
    def parse(cls, d):
        if len(d) != 200 or struct.unpack_from("<I", d)[0] != SONG_MAGIC or d[4] > 64 or d[5] > 1:
            raise FormatError("no song")
        s = cls([Row(d[8 + 3 * i] + 1, d[9 + 3 * i], d[10 + 3 * i]) for i in range(d[4])], ("LOOP", "STOP")[d[5]])
        s._rsv, s._spare = bytes(d[6:8]), bytes(d[8 + 3 * d[4]:])
        return s

    @classmethod
    def load(cls, path):
        return cls.parse(Path(path).read_bytes())

    def to_bytes(self, check=True):
        if check:
            self.check()
        b = struct.pack("<IBB", SONG_MAGIC, len(self.rows), _pick(self.at_end, ("LOOP", "STOP"), "at_end")) + self._rsv
        b += b"".join(bytes((r.pattern - 1, r.repeats, r._mute)) for r in self.rows)
        room = 200 - len(b)
        return b + (self._spare[-room:].rjust(room, b"\0") if room else b"")

    def save(self, path):
        Path(path).write_bytes(self.to_bytes())

    def check(self):
        _range(len(self.rows), 0, 64, "rows")
        for i, r in enumerate(self.rows):
            _range(r.pattern, 1, 16, f"row {i + 1} pattern")
            _range(r.repeats, 1, 32, f"row {i + 1} repeats")
            _range(r._mute, 0, 255, f"row {i + 1} mute")

    def bars(self, patterns):
        """its length in bars, with {1: Pattern, ..}"""
        return sum(patterns[r.pattern].bars() * r.repeats for r in self.rows)

    def seconds(self, patterns, bpm=120):
        """its length: each pattern at its own tempo, or at bpm (the song's) if it has none"""
        return sum(p.seconds(None if p.own_tempo else bpm) * r.repeats for r in self.rows for p in [patterns[r.pattern]])

    def describe(self):
        return "\n".join([f"{len(self.rows)} rows, at the end {self.at_end}"] + [f"  {i + 1:2} {r}" for i, r in enumerate(self.rows)])


# ------------------------------------------------------------------ an FM-1's flash, for the simulator ---
crc32 = zlib.crc32


class FlashImage:
    """a 1 MiB flash as the simulator starts with (FM1B_FLASH) or dumps (flash_dump): its patterns, presets and song.
    For tests alone: never for an FM-1."""
    BANK, SLOTS, SLOT, SONG = 0x97000, 32, 0x2000, 0xED000
    PRESETS = 0xE5000

    def __init__(self, data=None):
        self.b = bytearray(data if data is not None else b"\xFF" * 0x100000)
        if len(self.b) != 0x100000:
            raise FormatError("a flash image is 1 MiB")

    @classmethod
    def load(cls, path):
        return cls(Path(path).read_bytes())

    def save(self, path):
        Path(path).write_bytes(self.b)

    def _slots(self):
        """(place, pattern 0.., seq, size, own size) of every whole one"""
        for k in range(self.SLOTS):
            at = self.BANK + k * self.SLOT
            magic, n, size, seq, crc, hcrc = struct.unpack_from("<IHHIII", self.b, at)
            if magic != 0x50415431 or crc32(self.b[at:at + 16]) != hcrc or n > 16 or \
                    size not in (SIZE_V018, SIZE_V067, SIZE) or crc32(self.b[at + 256:at + 256 + size]) != crc:
                continue
            m, on, oc, oh = struct.unpack_from("<IIII", self.b, at + 32)
            own = on if size == SIZE and m == 0x314E574F and crc32(self.b[at + 32:at + 44]) == oh and on <= OWN_MAX and \
                crc32(self.b[at + 256 + size:at + 256 + size + on]) == oc else 0
            yield k, n, seq, size, own

    def pattern_bytes(self, n):
        """pattern n's (1..16; 17 the copy) file, as the companion reads it; None: empty"""
        best = max((s for s in self._slots() if s[1] == n - 1), key=lambda s: s[2], default=None)
        if not best:
            return None
        at = self.BANK + best[0] * self.SLOT + 256
        return bytes(self.b[at:at + best[3] + best[4]])

    def patterns(self):
        """{1: Pattern, ..}"""
        return {n: Pattern.parse(d) for n in range(1, 17) if (d := self.pattern_bytes(n))}

    def put_pattern(self, n, p):
        d = p if isinstance(p, bytes) else p.to_bytes()
        slots = list(self._slots())
        used = {s[0] for s in slots if s[1] != n - 1}
        k = next(k for k in range(self.SLOTS) if k not in used)
        for s in slots:
            if s[1] == n - 1:
                at = self.BANK + s[0] * self.SLOT
                self.b[at:at + self.SLOT] = b"\xFF" * self.SLOT
        at, size = self.BANK + k * self.SLOT, min(len(d), SIZE)
        page = bytearray(b"\xFF" * self.SLOT)
        page[256:256 + len(d)] = d
        if len(d) > SIZE:
            o = struct.pack("<III", 0x314E574F, len(d) - SIZE, crc32(d[SIZE:]))
            page[32:48] = o + struct.pack("<I", crc32(o))
        h = struct.pack("<IHHII", 0x50415431, n - 1, size, max((s[2] for s in slots), default=0) + 1, crc32(d[:size]))
        page[:20] = h + struct.pack("<I", crc32(h))
        self.b[at:at + self.SLOT] = page

    def _songs(self):
        for i in range(30):
            at = self.SONG + i // 15 * 0x1000 + i % 15 * 256
            crc, seq = struct.unpack_from("<II", self.b, at)
            if self.b[at + 8:at + 12] == b"SNG1" and crc32(self.b[at + 4:at + 208]) == crc:
                yield seq, bytes(self.b[at + 8:at + 208])

    def song(self):
        best = max(self._songs(), default=None)
        return Song.parse(best[1]) if best else None

    def put_song(self, s):
        d = s if isinstance(s, bytes) else s.to_bytes()
        rec = struct.pack("<I", max((x[0] for x in self._songs()), default=0) + 1) + d
        self.b[self.SONG:self.SONG + 0x2000] = b"\xFF" * 0x2000
        self.b[self.SONG:self.SONG + 208] = struct.pack("<I", crc32(rec)) + rec

    def put_preset(self, slot, d):
        """a user's preset (1..64) from a preset file's bytes, into the first free record (for a fresh image)"""
        d = bytes(d)
        for r in range(120):
            at = self.PRESETS + r // 15 * 4096 + r % 15 * 256
            if self.b[at:at + 256] == b"\xFF" * 256:
                h = struct.pack("<IHHII", 0x50525332, slot - 1, len(d), r + 1, crc32(d))
                self.b[at:at + 20 + len(d)] = h + struct.pack("<I", crc32(h)) + d
                return
        raise FormatError("no free preset record")


# ------------------------------------------------------------------ the simulator ---
def host():
    h = os.environ.get("TERYKONS_HOST") or ROOT / "terykons/build/host/terykons_host"
    if not Path(h).exists():
        raise FileNotFoundError(f"{h}: no simulator (python3 base/tools/build.py terykons --host, or TERYKONS_HOST=...)")
    return str(h)


def simulate(image, script, out=None):
    """the simulator's own script (base/host/plat_host.c's head) on a FlashImage -> (its exit code, what it printed);
    files it writes: in out"""
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(out or tmp)
        out.mkdir(parents=True, exist_ok=True)
        (Path(tmp) / "flash.bin").write_bytes(image.b)
        (Path(tmp) / "script.txt").write_text(script)
        r = subprocess.run([host(), str(Path(tmp) / "script.txt"), str(out)], capture_output=True, text=True,
                           env=dict(os.environ, FM1B_FLASH=str(Path(tmp) / "flash.bin")))
        return r.returncode, r.stdout + r.stderr


SONG_PAGE = "tap HOME\ntap HOME\ntap HOME\nwait 60\nexpect page 39\n"


def play(patterns, song=None, seconds=8, wav=None, more="", presets=None):
    """patterns {1: Pattern, ..} (and a Song, played from its first row; else pattern 1) in a simulator with nothing else
    on it; wav: the recording; presets {slot: preset file bytes}; more: script lines run at the end, still playing
    -> what the simulator printed. A FormatError if it refused something"""
    image = FlashImage()
    for n, p in patterns.items():
        image.put_pattern(n, p)
    for n, d in (presets or {}).items():
        image.put_preset(n, d)
    if song:
        image.put_song(song)
    wav = Path(wav).resolve() if wav else None
    script = f"wait 600\nexpect bank_live {len(patterns)}\n"
    if song:
        script += SONG_PAGE + f"expect song_n {len(song.rows)}\n"
    script += (f"wav {wav.name}\n" if wav else "") + "tap PLAY\n" + f"wait {int(seconds * 1000)}\n" + more + \
        ("\nwavstop\n" if wav else "\n")
    with tempfile.TemporaryDirectory() as tmp:     # (the simulator leaves its MIDI there too: only the recording is kept)
        rc, text = simulate(image, script, tmp)
        if rc:
            raise FormatError(text)
        if wav:
            wav.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(Path(tmp) / wav.name, wav)
    return text


# ------------------------------------------------------------------ the command line ---
def load(path):
    """a pattern or a song, whichever the file is"""
    d = Path(path).read_bytes()
    return Song.parse(d) if d[:4] == b"SNG1" else Pattern.parse(d)


def _put(args):
    pats, song = {}, None
    for a in args:
        n, _, f = a.partition("=")
        if n == "song":
            song = Song.load(f)
        else:
            pats[int(n)] = Pattern.load(f)
    return pats, song


def main(a):
    if len(a) < 2 or a[0] not in ("show", "check", "image", "extract", "play"):
        print(__doc__)
        return 2
    if a[0] in ("show", "check"):
        for f in a[1:]:
            x, same = load(f), None
            if a[0] == "check":
                same = x.to_bytes() == Path(f).read_bytes()
                print(f"{f}: {'good, comes back the same' if same else 'COMES BACK DIFFERENT'}")
                if not same:
                    return 1
            else:
                print(f"{f}: {x.describe()}")
    elif a[0] == "image":
        img = FlashImage()
        pats, song = _put(a[2:])
        for n, p in pats.items():
            img.put_pattern(n, p)
        if song:
            img.put_song(song)
        img.save(a[1])
    elif a[0] == "extract":
        img = FlashImage.load(a[1])
        Path(a[2]).mkdir(parents=True, exist_ok=True)
        for n in range(1, 17):
            if d := img.pattern_bytes(n):
                (Path(a[2]) / f"pattern{n:02}").write_bytes(d)
                print(f"pattern{n:02}: {len(d)} bytes")
        if img.song():
            img.song().save(Path(a[2]) / "song")
            print("song")
    else:
        pats, song = _put(a[3:])
        print(play(pats, song, float(a[2]), a[1]))
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except (FormatError, OSError) as e:
        sys.exit(f"patternfile: {e}")
