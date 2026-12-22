#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Terykons' factory music: pieces written in Python, played by the firmware's own engine in the host simulator, recorded
and measured. Nothing is done to the sound outside the firmware.

A piece is a file with a function piece() that returns a Piece:

    from studio import *
    def piece():
        p = Pattern(bpm=126, swing=55); ...
        return Piece("CLUB", "A", "TITLE", {1: p}, master=Master(drive=20, glue=40, attack=60, low=1.5), bars=16)

    studio.py render FILE.py [FILE.py ..] [--out DIR] [--fast]   DIR/STYLE-VARIANT.wav, .json (and stems/); --fast: no stems kept
    studio.py show DIR/STYLE-VARIANT.json                          the figures again
    studio.py page DIR                                             DIR/index.html: all of it to listen to, side by side

The simulator: TERYKONS_HOST, else terykons/build/host/terykons_host."""
import argparse
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "docs" / "tools"))
from patternfile import (ALL, ENGINE_NAMES, FlashImage, Fx, Mix, Own, Pattern, Row, Song, Sound, factory, note,   # noqa: E402,F401
                         simulate)

# ------------------------------------------------------------------ words for sounds ---
# CHORDS' chord (harmonics), STRING MCH's and CHIPTUNE's too: semitones above the note
CHORD = {n: round((i + .5) / 11 / 1.02 * 100) for i, n in enumerate(("oct", "5", "sus4", "m", "m7", "m9", "m11", "69", "M9", "M7", "M"))}
_PATCHES = {"6-OP FM 1": "SOLID BASS|MOOGER LOW|LEADERTAPE|MORHOL TB1|BASS 3|BILL BASS|BASS 1|ELEC BASS|S.BAS 27.7|RESONANCES|SYN-BASS 2|"
            "PRC SYNTH1|CROMA 2|ANALOG 4|ANALOG A|ANALOG 6|CS 80|INSERT 1|SPIRAL|DX-TROTT|GASHAUS|RING DING|PAPAGAYO|WINEGLASS|AMYTAL|"
            "FAIRLIGHT|*PPG*VOL.1|*PPG*VOL.2|*FAIRL. 3|*VOCODER 2|*SEQUENCE|BOUNCE 4",
            "6-OP FM 2": "E.PIANO 1|FENDER 1|WINTRHODES|RS-EP C|*MARK III|CLAV-E.PNO|SYN-CLAV|CLAVINET|PIANO 5|GRD PIANO1|STEINWAY|"
            "GUIT ACOUS|SITAR|KOTO|HARPSICH 1|CLAV 3|XYLOPHONE|MARIMBA|VIBE 1|GLOKENSPL|BELL C|BELLS|TUB BELLS|GONG 2|KETTLE 6|MID DRM 3|"
            "ORI DRUM 1|WOOD 6|LATN DRM 4|CIMBAL|SYNDM 25.8|B.DRM-SNAR",
            "6-OP FM 3": "CLICK 124|*HAMMOND 1|E.ORGAN 3|60-S ORGAN|OPTIC 28|PIPES 1|PIPES 3|PIPES 2|JX-33-P|SOUNDTRACK|ICE PAD 2|M1 PADS|"
            "CARLOS 2|SOFT TOUCH|*PLANETS|CIRRUS|ENTRIX|MAL POLY|TEXTURES 6|ETHERIAL5A|'AIRY'|BORON A|VANGELIS 1|STRINGS C|STRINGS 3|"
            "STRINGS 2|STRINGS 7|FULL STRIN|SYN-ORCH|BRASS 1|BRASS 6 BC|BR TRUMPET"}
PATCH = {n: (e, -(-i * 10000 // 3264)) for e, t in _PATCHES.items() for i, n in enumerate(t.split("|"))}   # its engine, HARMONICS
WARM, TUBE, TAPE, DIRTY = 0, 1, 2, 3          # DRIVE's types
SINE, TRIANGLE, SQUARE = 0, 1, 2              # SUB's waves
_SYN = {"timbre": ("osc", 0), "morph": ("osc", 1), "harm": ("osc", 2), "lfo_rate": ("lfo", 0), "lfo_depth": ("lfo", 1),
        "attack": ("env", 0), "decay": ("env", 1), "release": ("env", 2), "sustain": ("env", 3), "exp": ("env", 4), "short": ("env", 5),
        "cutoff": ("flt", 0), "res": ("flt", 1), "env": ("flt", 3), "key": ("flt", 4), "drive": ("chr", 0), "dtype": ("chr", 1),
        "drift": ("chr", 2), "sub": ("chr", 3), "subwave": ("chr", 4), "suboct": ("chr", 5), "detune": ("chr", 7), "spread": ("chr", 8)}
_LFO = {"timbre": 0, "morph": 50, "pitch": 100, "cutoff": 101}
_CTL = {"tune": 0, "level": 1, "aux": 2, "accent": 4}
_DRUM = {"tone": ("osc", 0), "decay": ("osc", 1), "body": ("osc", 2), "clean": ("osc", 2), "tune": ("lfo", 0),
         "punch": ("env", 0), "snappy": ("env", 0), "noise": ("env", 0), "sweep": ("env", 1), "sdrive": ("env", 1),
         "drive": ("env", 2), "slevel": ("env", 2)}


def synth(engine, bank=None, extra=None, **v):
    """a synth track's sound: a bank's (or the engine's INIT) with these values. Besides those of _SYN: patch "E.PIANO 1" (its engine
    comes with it), chord "m9", ftype "LP" .. "DIRTY", lfo "timbre" "morph" "pitch" "cutoff", unison 1..4, tune (semitones), level,
    aux; extra {n: value}: the engine's own extra controls (docs/data/engines.json), 0..100, 255 AUTO"""
    if engine in PATCH:
        v["patch"], engine = engine, PATCH[engine][0]
    s = factory(engine, bank) if bank else Sound(engine)
    if v.pop("auto", 0):                               # (the bank's extra controls back to AUTO: MORPH and HARMONICS do what they say)
        s.controls[8:] = b"\xFF" * 156
    if "patch" in v:
        if s.controls[3] & 1:                          # (the bank's edited copy of a patch gives way to the patch named)
            s.controls[3] &= ~1
            s.controls[8:] = b"\xFF" * 156
        s.osc[2] = PATCH[v.pop("patch")][1]
    if "chord" in v:
        s.osc[2] = CHORD[v.pop("chord")]
    if "ftype" in v:
        t = ("LP", "BP", "HP", "LADDER", "ACID", "DIRTY").index(v.pop("ftype"))
        s.flt[2], s.chr[9] = (t, 0) if t < 3 else (0, t - 2)
    if "vel" in v:
        s.vel = v.pop("vel")
    if "lfo" in v:
        s.lfo[2] = _LFO[v.pop("lfo")]
    if "unison" in v:
        s.chr[6] = v.pop("unison") - 1
    if "tune" in v:
        s.controls[0] = 50 + round(v.pop("tune") * 2)
    for k, x in v.items():
        if k in _SYN:
            a, i = _SYN[k]
            getattr(s, a)[i] = x
        else:
            s.controls[_CTL[k]] = x
    for i, x in (extra or {}).items():
        s.controls[8 + i] = x
    s.check(engine)
    return s


def drum(engine, bank="CLUB", **v):
    """a drum's: a bank's with tune (0..100, 50 the middle, half a semitone a step), decay, tone, body, clean; a kick's punch, sweep, drive;
    a snare's snappy, a hat's noise, both's sdrive, slevel; click, color; level, accent"""
    s = factory(engine, bank, drum=True)
    for k, x in v.items():
        if k in _DRUM:
            a, i = _DRUM[k]
            getattr(s, a)[i] = x
        else:
            s.controls[{"click": 2, "color": 0, "level": 1, "accent": 4}[k]] = x
    s.check(engine)
    return s


def own(p, sounds, mixer, voices=(1, 1, 1, 1)):
    """the pattern's own sounds and mixer: {track: Sound}, {track: (vol, send, pan[, width])}; a track not named stays silent"""
    names = ("S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4")
    rest = {t: synth("VA VCF") if t[0] == "S" else drum(("KICK", "SNARE", "HI-HAT", "HI-HAT")[int(t[1]) - 1]) for t in names}
    mix = []
    for t in names:
        m = tuple(mixer.get(t, (100, 0, 50)))
        mix.append(Mix(m[0], m[1], m[2], width=m[3] if len(m) > 3 else 0))
    p.own = Own([sounds.get(t, rest[t]) for t in names], voices, mix)
    return p


MASTER_REST = dict(drive=0, warmth=40, blend=75, glue=0, attack=81, release=100, mix=100, low=0.0, mid=0.0, high=0.0, freq=50, gain=0.0)


class Master:
    """what the whole song has: MASTER's DRIVE, WARMTH, MIX (blend); GLUE, ATTACK, RELEASE (100 AUTO), MIX; EQ's LOW, MID,
    HIGH in dB (half a dB a step), FREQ 0..100 (200 Hz .. 5 kHz)"""

    def __init__(self, **v):
        self.__dict__.update(MASTER_REST)
        for k, x in v.items():
            if k not in MASTER_REST:
                raise ValueError(f"Master: no {k}")
            setattr(self, k, x)

    def script(self):
        """the FX pages' knobs turned from where a new FM-1 has them, each read back"""
        out = ["tap FX", "wait 60", "tap FX", "wait 60", "tap FX", "wait 60", "tap FX", "wait 60", "expect page 27"]
        pages = [("drive", "warmth", "blend", "gain"), ("glue", "attack", "release", "mix"), ("low", "mid", "high", "freq")]
        for n, names in enumerate(pages):
            if n:
                out += ["tap FX", "wait 240", f"expect page {36 + n}"]
            for i, k in enumerate(names):
                a, b = MASTER_REST[k], getattr(self, k)
                if k in ("low", "mid", "high"):
                    a, b = 24, 24 + round(b * 2)
                if k == "gain":
                    b = round(b * 2)
                if a != b:
                    out += [f"turn K{i + 1} {b - a}", "wait 60"]
                out.append(f"expect param{i} {b}")
        return "\n".join(out) + "\n"


class Piece:
    def __init__(self, style, variant, title, patterns, master=None, song=None, bars=16, about="", tail=2.0):
        self.style, self.variant, self.title, self.patterns = style, variant, title, patterns
        self.master, self.song, self.bars, self.about, self.tail = master or Master(), song, bars, about, tail

    @property
    def name(self):
        return f"{self.style.lower().replace(' ', '-')}-{self.variant.lower()}"

    def seconds(self):
        if self.song:
            return self.song.seconds(self.patterns)
        p = self.patterns[min(self.patterns)]
        return self.bars * 240 / p.bpm

    def engines(self):
        """{track: engine's name} over all its patterns"""
        out = {}
        for p in self.patterns.values():
            for t, k in enumerate(p.tracks):
                if not k.on():
                    continue
                e = {ENGINE_NAMES[x] for (tt, s, n), (v, x) in p.locks.items() if tt == t and n == "sound"}
                if p.own and p.own.sounds:
                    e = e or {ENGINE_NAMES[p.own.sounds[t].engine]}
                out.setdefault(k.name, set()).update(e)
        return {k: sorted(v) for k, v in sorted(out.items(), key=lambda x: "SD".index(x[0][0]) * 4 + int(x[0][1]))}


_tool = threading.Lock()


COST = (3, 5, 2, 4, 3, 4, 3, 3, 1, 3, 2, 5, 4, 3, 2, 2, 2, 3, 4, 4, 4, 3, 3, 2, 1, 2, 3)     # (dsp/grav_plaits.cpp's ENGINE_COST: bars)


def load_guess(piece):
    """a guess of the FM-1's average load, per cent, from what was measured on one: 1.6.1's CLUB (21 bars of engines, three driven
    voices, the effect on) 67; a driven voice 2.7 (PERFORMANCE_0.73), MASTER's DRIVE 6, GLUE and EQ 5 (RELEASE_1.4.0); a bar about
    1.8. Over 85 is too much. The heaviest pattern's"""
    most = 0.
    for p in piece.patterns.values():
        g = 67.
        bars = driven = 0
        for t, k in enumerate(p.tracks):
            if not k.on():
                continue
            own = p.own.sounds[t] if p.own and p.own.sounds else None
            es = [x for (tt, _, n), (_, x) in p.locks.items() if tt == t and n == "sound"] + ([own.engine] if own else [])
            n = max(1, p.own.voices[t]) if own and t < 4 else 1
            bars += n * max((COST[e] for e in es), default=3)
            driven += n * bool(own and t < 4 and own.chr[0]) if own else t < 3
        g += 1.8 * (bars - 21) + 2.7 * (driven - 3)
        m = piece.master
        g += 6 * bool(m.drive and m.blend) + 5 * bool(m.glue or m.low or m.mid or m.high)
        most = max(most, g)
    return round(most)


def report_tool():
    exe = Path(tempfile.gettempdir()) / f"terykons_audio_report_{os.getuid()}"
    src = ROOT / "docs" / "tools" / "audio_report.c"
    with _tool:
        if not exe.exists() or exe.stat().st_mtime < src.stat().st_mtime:
            tmp = exe.with_suffix(f".{os.getpid()}")
            subprocess.run(["cc", "-O2", "-o", str(tmp), str(src), "-lm"], check=True)
            tmp.replace(exe)
    return str(exe)


def measure(wav, left=0, right=1):
    r = subprocess.run([report_tool(), str(wav), str(left), str(right)], capture_output=True, text=True, check=True)
    return json.loads(r.stdout)


def render(piece, out, fast=False):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    for p in piece.patterns.values():
        p.check()
    image = FlashImage()
    for n, p in piece.patterns.items():
        image.put_pattern(n, p)
    if piece.song:
        image.put_song(piece.song)
    script = "wait 600\n" + f"expect patterns_used {sum(1 << n - 1 for n in piece.patterns)}\n" + piece.master.script() + "tap HOME\nwait 60\n"
    if piece.song:
        script += "tap HOME\ntap HOME\ntap HOME\nwait 60\nexpect page 39\n" + f"expect song_n {len(piece.song.rows)}\n"
    raw = out / f"{piece.name}.10ch.wav"
    stops = piece.song and piece.song.at_end == "STOP"       # (it has stopped by itself then: PLAY would start it again)
    script += (f"usbwav {raw.name}\ntap PLAY\nwait {int(piece.seconds() * 1000)}\n{'' if stops else 'tap PLAY'}\nwait {int(piece.tail * 1000)}\nusbwavstop\n"
               "expect seq_skip 0\n")
    rc, text = simulate(image, script, out)
    if rc:
        raise SystemExit(f"{piece.name}: the simulator refused\n{text[-1500:]}")
    wav = out / f"{piece.name}.wav"
    ff = ["ffmpeg", "-v", "error", "-y", "-i", str(raw)]
    subprocess.run(ff + ["-af", "pan=stereo|c0=c0|c1=c1", "-c:a", "pcm_s16le", str(wav)], check=True)
    stems = {}
    for t, name in enumerate(("S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4")):
        m = measure(raw, 2 + t, 2 + t)
        stems[name] = {k: m[k] for k in ("lufs_i", "peak_db", "crest_db", "centroid_hz", "bands") if k in m}
    m = measure(wav)
    first = piece.patterns[min(piece.patterns)]
    info = dict(style=piece.style, variant=piece.variant, title=piece.title, about=piece.about, bpm=first.bpm, swing=first.swing,
                seconds=round(piece.seconds(), 2), bars=piece.song.bars(piece.patterns) if piece.song else piece.bars,
                engines=piece.engines(), master=piece.master.__dict__, patterns=len(piece.patterns),
                locks=[len(p.locks) for p in piece.patterns.values()], song=bool(piece.song), load=load_guess(piece), mix=m, stems=stems)
    (out / f"{piece.name}.json").write_text(json.dumps(info))
    if fast:
        raw.unlink()
    return info


BANDS = ("20", "45", "90", "180", "350", "700", "1k4", "2k8", "5k6", "11k")
# what nine records the user goes by have there, a middle one of them (Hawtin, Casper, Shadow Dancer, Posthuman, VonStroke ..), and how far is far
RECORDS = (-9, -3, -8, -12, -15, -16.5, -16.5, -18.5, -19.5, -27)
FAR = (6, 2, 2.5, 3, 3, 3, 3, 3.5, 4, 5)


def show(i):
    m = i["mix"]
    print(f"== {i['style']} {i['variant']} \"{i['title']}\"  {i['bpm']} BPM  {i['bars']:g} bars  {i['seconds']:g} s  locks {i['locks']}  load ~{i['load']}%")
    print(f"   LUFS {m['lufs_i']:6.1f}  S-max {m['lufs_s_max']:6.1f}  LRA {m['lra']:4.1f}  TP {m['true_peak_db']:5.1f}  crest {m['crest_db']:4.1f}"
          f"  corr {m['correlation']:.2f} low {m['correlation_low']:.2f}  bal {m['balance_db']:+.1f}  centroid {m['centroid_hz']:.0f}  clip {m['clipped']}  jumps {m['jumps']}  dc {max(abs(m["dc_l"]), abs(m["dc_r"])):.4f}")
    print("   band " + " ".join(f"{b:>6}" for b in BANDS))
    print("   mix  " + " ".join(f"{b:6.1f}" for b in m["bands"].values()))
    off = [b - r for b, r in zip(m["bands"].values(), RECORDS)]
    print("   off  " + " ".join(f"{d:+5.1f}{'!' if abs(d) > f else ' '}" for d, f in zip(off, FAR)) + "  (against records: ! too far)")
    for k, s in i["stems"].items():
        if s["peak_db"] > -90:
            print(f"   {k}   " + " ".join(f"{b:6.1f}" for b in s["bands"].values()) + f"   LUFS {s['lufs_i']:6.1f} pk {s['peak_db']:5.1f} cr {s['crest_db']:4.1f}  {', '.join(i['engines'].get(k, []))}")


def load(path):
    others = [d for d in HERE.iterdir() if d.is_dir()]
    for k, m in list(sys.modules.items()):       # (another style's a.py is not this one's)
        if Path(getattr(m, "__file__", None) or "/").parent in others:
            del sys.modules[k]
    sys.path[:] = [p for p in sys.path if Path(p or ".") not in others]
    spec = importlib.util.spec_from_file_location(Path(path).stem, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m.piece()


ORDER = ("TECHNO", "DUB TECHNO", "AMBIENT", "ELECTRO", "HARD TECHNO", "ACID TECHNO")


def page(folder):
    """DIR/index.html: the pieces in DIR side by side with the demos of before (DIR/STYLE-orig.json, .wav), for listening"""
    out, all_ = Path(folder), []
    about = json.loads((HERE / "about.json").read_text())        # (in Russian: whoever chooses reads it)
    for f in out.glob("*.json"):
        d = json.loads(f.read_text())
        wav, mp3, png = out / (f.stem + ".wav"), out / (f.stem + ".mp3"), out / (f.stem + ".png")
        if not mp3.exists() or mp3.stat().st_mtime < wav.stat().st_mtime:
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(wav), "-c:a", "libmp3lame", "-b:a", "256k", str(mp3)], check=True)
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(wav), "-lavfi",
                            "showspectrumpic=s=1000x320:scale=log:fscale=log:start=25:stop=16000:legend=0:color=magma:drange=70:limit=-12", str(png)], check=True)
        m = d["mix"]
        m["wave"] = [round(v, 3) for v in m["wave"]]
        all_.append({k: d.get(k) for k in ("style", "variant", "title", "about", "bpm", "seconds", "engines", "load", "master")} |
                    dict(mix=m, file=mp3.name, png=png.name, about=about.get(f.stem, d.get("about"))))
    rank = {"BEFORE": 0, "ORIG": 0, "SONG": 1, "D": 1.5, "E": 1.6, "LOW": 2, "WARM": 8, "DEMO": 2, "LIVE": 9}
    all_.sort(key=lambda d: (ORDER.index(d["style"]) if d["style"] in ORDER else 9, rank.get(d["variant"], 3), d["variant"]))
    html = (HERE / "player.html").read_text().replace("/*DATA*/[]", json.dumps(all_, ensure_ascii=False).replace("</", "<\\/")).replace("/*RECORDS*/[]", str(list(RECORDS)))
    (out / "index.html").write_text(html)
    print(f"{out / 'index.html'}: {len(all_)} pieces")


def main():
    sys.modules["studio"] = sys.modules["__main__"]
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("what", choices=["render", "show", "page"])
    a.add_argument("files", nargs="+")
    a.add_argument("--out", default=str(HERE / "out"))
    a.add_argument("--fast", action="store_true")
    o = a.parse_args()
    for f in o.files:
        if o.what == "page":
            page(f)
            continue
        show(json.loads(Path(f).read_text()) if o.what == "show" else render(load(f), o.out, o.fast))


if __name__ == "__main__":
    main()
