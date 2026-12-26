#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""TERYKONS ACADEMY's lessons, played in the simulator: docs/content/academy/NN-slug.json (the format: docs/DOCUMENTATION_PIPELINE.md).

    lesson.py show  [N ..]      what the FM-1 says after each action (for whoever writes a lesson)
    lesson.py fill  [N ..]      writes those words into the lesson's file, after " = " (then read them: they are what the text must tell)
    lesson.py check [N ..]      each lesson replayed on an FM-1: a new one, or as its "from" lesson left it. Fails when a step does not
                                say what the lesson tells; the words of all six languages looked over; with --make writes
                                docs/content/academy/made/SLUG.json (what the page and the interactive lesson take from the FM-1)
    lesson.py shots [N ..]      the screens: docs/content/academy/screens/SLUG-STEP.png
    lesson.py audio [N ..]      the takes: terykons/site/audio/academy/SLUG-TAKE.mp3 (USB 1-2, the mix as a computer gets it, 160 kbit/s);
                                those that are compared also as SLUG-TAKE-loop.mp3, cut to whole bars, the echo's tail at its beginning
    lesson.py levels [N ..]     the takes' figures against the records the user goes by (terykons/music/studio.py)

The simulator: --host, TERYKONS_HOST, else terykons/build/host/terykons_host. Lessons run side by side, four at once at most."""
import argparse
import base64
import json
import os
import re
import subprocess
import sys
import tempfile
import threading
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "docs/content/academy"
MADE, SCREENS, AUDIO = SRC / "made", SRC / "screens", ROOT / "terykons/site/audio/academy"
LANGS = ("uk", "en", "ru", "es", "fr", "de")
sys.path.insert(0, str(Path(__file__).resolve().parent))
from patternfile import FlashImage, note_name          # noqa: E402

USERS, SONG_FILE = range(7, 17), 80                    # the patterns that are the visitor's (1..6: the demos); the song among the FM-1's files (terykons/files.c)

KNOBS = ("K1", "K2", "K3", "K4", "SELECT", "PRESET", "ALGORITHM")
BUTTONS = ("FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+")
TRACKS = ("S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4")
ASK = ("page", "track", "step_mode", "seq_page", "seq_playing", "rec", "octave")       # app_expect's names, read after each action
STEP_NAMES = ("NOTE", "VELOCITY", "DURATION", "MICRO", "RATCHET", "COND", "SLIDE")
OBJ_SETTINGS = 0


# ------------------------------------------------------------------ an action ---
class Action:
    """"[HOME] W7 = PATTERN 7": keys held, then keys pressed one after another and knobs turned by clicks ("K1 +12 = TEMPO 132",
    "[SAVE] SELECT +3 W1 = PRESET SAVED"), or "wait MS" / "wait 2 bars"; after " = " what the FM-1 says at its end, word for word.
    In "tries" also "sim usbnet 1, wait 8000 = LINK 1 PEER": the simulator's own commands, for what is round the FM-1 (a computer, another Link member)"""

    def __init__(self, text):
        self.text = text
        a, _, says = text.partition(" = ")
        if a.startswith("sim "):
            self.says, self.held, self.ops, self.keys, self.wait, self.knob, self.n, self.kind = says.strip(), [], [], [], None, None, 0, "sim"
            self.lines = [x.strip() for x in a[4:].split(",")]
            return
        m = re.fullmatch(r"(?:\[([^\]]+)\]\s*)?(.*)", a.strip())
        self.says, self.held, do = says.strip(), (m.group(1) or "").split(), m.group(2).split()
        self.ops, self.wait = [], None                  # ops: ("key", "W1") or ("turn", "K1", +12)
        if do and do[0] == "wait":
            self.wait = (float(do[1]), "bars") if len(do) == 3 and do[2] in ("bars", "bar") else (int(do[1]), "ms")
        elif not do:
            raise ValueError(f"{text!r}: nothing to do")
        if self.wait and self.wait[1] == "bars" and self.held:
            raise ValueError(f"{text!r}: a key is held for so many ms, not bars")
        while do and not self.wait:
            c = do.pop(0)
            if c in KNOBS:
                if not do or not re.match(r"[+-]\d+$", do[0]):
                    raise ValueError(f"{text!r}: {c} is turned by +N or -N clicks")
                self.ops.append(("turn", c, int(do.pop(0))))
            else:
                self.ops.append(("key", c))
        self.keys = [o[1] for o in self.ops if o[0] == "key"]
        self.knob, self.n = (self.ops[0][1:] if len(self.ops) == 1 and not self.keys else (None, 0))
        self.kind = "wait" if self.wait else "turn" if self.knob else "tap"
        for c in self.held + self.keys:
            if c not in BUTTONS and not re.fullmatch(r"W([1-9]|1[0-6])|B([1-9]|1[01])", c):
                raise ValueError(f"{text!r}: no control {c}")

    @staticmethod
    def key(c, down):
        if c in BUTTONS:
            return f"{'press' if down else 'release'} {c}"
        return f"key {c[0].lower()}{int(c[1:]) - 1} {'down 100' if down else 'up'}"

    def script(self, bpm):
        out = []
        if self.kind == "sim":
            return self.lines + ["wait 240"]
        for c in self.held:                             # (SAVE shows its slots 0.3 s after it is held, and takes a key only then)
            out += [self.key(c, 1), f"wait {400 if c == 'SAVE' else 60}"]
        if self.wait:
            out.append(f"wait {self.wait[0] if self.wait[1] == 'ms' else round(self.wait[0] * 240000 / bpm)}")
        for o in self.ops:
            if o[0] == "turn":
                out += [f"turn {o[1].replace('ALGORITHM', 'ALGO')} {o[2]} 40", "wait 120"]
            else:
                out += [self.key(o[1], 1), "wait 60", self.key(o[1], 0), "wait 80"]
        for c in reversed(self.held):
            out += [self.key(c, 0), "wait 60"]
        return out + ["wait 240"]


# ------------------------------------------------------------------ a lesson ---
class Lesson:
    def __init__(self, path):
        self.path = Path(path)
        d = self.data = json.loads(self.path.read_text(encoding="utf-8"))
        self.n, self.slug = d["n"], self.path.stem
        self.steps = d["steps"]
        for s in self.steps:
            s["acts"] = [a if a.split()[0] == "shot" else Action(a) for a in s["do"]]
            if any(not isinstance(a, str) and a.kind == "sim" for a in s["acts"]):
                raise ValueError(f"{self.path.stem}: step {s['id']}: sim is for tries only: a visitor's FM-1 has no such thing")
        self.tries = [dict(q, acts=[Action(a) for a in q["do"]]) for q in d.get("tries", [])]
        self.lock, self.flash, self.done = threading.Lock(), None, None


def lessons(which=()):
    out = {x.n: x for x in (Lesson(f) for f in sorted(SRC.glob("[0-9][0-9]-*.json")))}
    for n in which:
        if n not in out:
            raise SystemExit(f"no lesson {n}")
    return out


class Tool:
    names = {p["name"] for p in json.loads((ROOT / "docs/data/params.json").read_text(encoding="utf-8"))["params"]} | {"PRESET", "ALGO"}

    def __init__(self, host):
        self.host = host
        if not Path(host).exists():
            raise SystemExit(f"{host}: no simulator (python3 base/tools/build.py terykons --host, or --host, or TERYKONS_HOST)")
        self.all = lessons()
        self.tmp = tempfile.TemporaryDirectory(prefix="terykons-lesson-")

    def simulate(self, name, script, flash=None):
        """-> (its folder, what it printed)"""
        out = Path(self.tmp.name) / name
        out.mkdir(exist_ok=True)
        (out / "script.txt").write_text("\n".join(script) + "\n")
        env = dict(os.environ)
        env.pop("FM1B_FLASH", None)
        if flash:
            env["FM1B_FLASH"] = str(flash)
        r = subprocess.run([self.host, str(out / "script.txt"), str(out)], capture_output=True, text=True, env=env, cwd=out)
        return out, r.stdout + r.stderr

    def start(self, x):
        """the FM-1 as the lesson finds it: (script's first lines, the flash it starts with)"""
        n = x.data.get("from")
        if n is None:
            return ["demos_new 1", "reboot", "wait 2500"], None
        return ["wait 1200"], self.run(self.all[n]).flash

    def run(self, x):
        """the whole lesson once; kept: x.done = [(step, action, said, state)], x.flash = the FM-1 after it, x.first its state before"""
        with x.lock:
            if x.done is None:
                self._run(x)
        return x

    def _run(self, x):
        bpm = x.data["bpm"]
        head, flash = self.start(x)
        ask = ["where", "wait 40", "grid"] + [f"expect {k} -999" for k in ASK]
        s = head + ["listen", "wait 60", "leds"] + ask
        acts = []
        for i, step in enumerate(x.steps):
            for a in step["acts"]:
                if isinstance(a, str):
                    continue
                s += ["leds"] + a.script(bpm) + ask
                acts.append((i, a))
            for e in step.get("expect", []):
                s.append("expect " + e)
        s += ["leds", "wait 200", "flash_dump end.bin"]
        out, text = self.simulate(f"{x.slug}-run", s, flash)
        parts = re.split(r"^  leds:.*$", text, flags=re.M)
        if len(parts) != len(acts) + 3:
            raise SystemExit(f"{x.slug}: the simulator stopped short\n{text[-1500:]}")
        x.first, x.done, x.wrong, x.vocabulary = self.read(parts[1])[1], [], [], set()
        stood = 0
        for (i, a), p in zip(acts, parts[2:]):
            said, state = self.read(p)
            stood = next((int(t.split()[2]) for t in reversed(said) if re.fullmatch(r"REC STEP \d+", t)), stood)
            state["rec_step"] = stood
            x.done.append((i, a, said, state))
            x.vocabulary |= set(said)
            where = f"{x.slug}: step {i + 1} ({x.steps[i]['id']}), {a.text!r}"
            if a.says and a.says != (said[-1] if said else ""):
                x.wrong.append(f"{where}: says {said[-1] if said else 'nothing'!r}")
            if a.kind == "turn" and state["page_name"] == "SEQ" and len([k for k in a.held if k[0] == "W"]) > 1:
                x.wrong.append(f"{where}: on the grid a turn changes one held step, the last pressed: a turn for each")
            x.wrong += [f"{where}: {m}" for m in re.findall(r"^FAIL (?!expect \w+ == -999).*$", p, flags=re.M)]
        x.flash = out / "end.bin"
        if x.done[-1][3]["seq_playing"]:
            x.wrong.append(f"{x.slug}: still playing at its end")
        if x.done[-1][2][-1:] != ["SAVED"] and not x.data.get("unsaved"):
            x.wrong.append(f"{x.slug}: its last action is not SAVE")

        self.tried(x, head, flash, bpm)

    def tried(self, x, head, flash, bpm):
        """what the text tells beside the steps (a mistake, a further experiment), done after a step and forgotten"""
        ids, x.trial = [s["id"] for s in x.steps], []
        for k, q in enumerate(x.tries):
            s = list(head)
            for i, a, *_ in x.done:
                if i <= ids.index(q["after"]):
                    s += a.script(bpm)
            s += ["listen", "wait 60"]
            for a in q["acts"]:
                s += ["leds"] + a.script(bpm)
            _, text = self.simulate(f"{x.slug}-try{k}", s + ["leds"], flash)
            parts = re.split(r"^  leds:.*$", text, flags=re.M)
            for a, p in zip(q["acts"], parts[1:]):
                said = self.read(p)[0]
                x.trial.append((a, said))
                x.vocabulary |= set(said)
                if a.says and a.says != (said[-1] if said else ""):
                    x.wrong.append(f"{x.slug}: tried after {q['after']}, {a.text!r}: says {said[-1] if said else 'nothing'!r}")

    @staticmethod
    def read(text):
        said = [m for m in re.findall(r"^said!?: (.*)$", text, flags=re.M)]
        state = {k: int(v) for k, v in re.findall(r"^FAIL expect (\w+) == -999, got (-?\d+)$", text, flags=re.M)}
        for n, t in re.findall(r"^  grid: P(\d+) (.*)$", text, flags=re.M):
            state.update(pattern=int(n), grid={k: [int(i) for i in v.split(",")] for k, v in (x.split("=") for x in t.split()) if v})
        for t in said:
            m = re.match(r"TERYKONS\. OCTAVE \S+ WAVE (.+?)\. TRACK (\w\d)\. TEMPO (\d+)\. PAGE (.+?)\. PRESET (.+?)(?:\. MIDI IN.*)?$", t)
            if m:
                state.update(engine=m.group(1), trk=m.group(2), bpm=int(m.group(3)), page_name=m.group(4), preset=m.group(5))
        return [t for t in said if not t.startswith("TERYKONS. ")], state

    # ---- what the page takes from the FM-1
    def made(self, x):
        self.run(x)
        img = FlashImage.load(x.flash)
        out = {"about": "Made by docs/tools/lesson.py check --make: not written by hand.", "acts": [], "sounds": {}, "values": [], "tracks": {}, "before": {}}
        rows = [[] for _ in x.steps]
        before, vals, slot, maps = x.first, {}, [1, 1], {}
        for i, a, said, st in x.done:
            rows[i].append({"until": self.until(a, said, before, st), "said": said[-1] if said else "", "page": st["page_name"], "track": st["trk"],
                            **({"now": st["grid"]} if st["grid"] != before["grid"] else {})})
            if a.kind == "turn" and said and a.knob[0] == "K" and not any(k[0] in "WB" for k in a.held):
                u, page = named(said), {"HOME": "TEMPO", "SEQ": "TEMPO"}.get(st["page_name"], st["page_name"])
                name, _, trk = u["heard"].rpartition(" ")
                if trk not in TRACKS:
                    name, trk = u["heard"], st["trk"] if x_track(page) or u["heard"] in ("LENGTH", "DOUBLE") else ""
                if page == "MAP":                        # (a slot of a macro: one row)
                    what, _, to = said[-1].partition(" ")
                    if what in ("MACRO", "SLOT"):
                        slot[what == "SLOT"] = int(to)
                    else:
                        maps.setdefault(tuple(slot), {})[what] = to
                elif page != "LIVE":                     # (MORPH is played, not set)
                    for p in ("SIDECHAIN", "SC TIME") if page in ("SIDECHAIN", "SC TIME") else (page,):
                        vals.pop((trk, p, name), None)         # (the sidechain's knobs are on two pages)
                    vals[(trk, page, name)] = u["value"]
            if a.kind == "turn" and a.knob in ("PRESET", "ALGORITHM") or a.kind == "tap" and "SAVED" in "".join(said[-1:]) and "SAVE" in a.held:
                out["sounds"][st["trk"]] = {"engine": st["engine"], "preset": st["preset"]}
            before = st
        out["acts"] = rows
        out["values"] = [[t, p, n, v] for (t, p, n), v in vals.items()] + \
                        [["", "MAP", f"{MACROS[m - 1]}, SLOT {k}", f"{v.get('TARGET') or MAPPED.get((m, k), '')} {v.get('DEPTH', '')}".strip()] for (m, k), v in sorted(maps.items())]
        main = x.data.get("pattern", 7)
        out["first"], out["tracks"] = x.first["grid"], grid(img, main)
        more = {n: g for n in USERS if n != main and (g := grid(img, n))}
        song = img.song()
        n = x.data.get("from")
        if n is not None:
            y = self.run(self.all[n])
            was = FlashImage.load(y.flash)
            out["before"] = grid(was, main)
            out["state"] = state(was, y.done[-1][3]["pattern"], x.data.get("demos"))
            more = {n: g for n, g in more.items() if g != grid(was, n)}
            song = song if song and (not was.song() or was.song().to_bytes() != song.to_bytes()) else None
        if more:
            out["more"] = {str(n): g for n, g in more.items()}
        if song and song.rows:
            out["song"] = [[r.pattern, r.repeats, r.mute] for r in song.rows]
        out["sounds"] = dict(sorted(out["sounds"].items(), key=lambda t: TRACKS.index(t[0])))
        return out

    @staticmethod
    def until(a, said, was, st):
        """what the page waits for (terykons/web/lesson/player.js), one of
          {"page": P}  {"track": T}  {"playing": bool}  {"wait": ms}
          {"grid": [the steps switched on], "track": T}       {"heard": NAME, "value": V, "page": P, "track": T}  a knob's or a key's value
          {"said": [all of these, once each]}                 {"rec": {step: key}, "to": the step recording stands on then}
          {"played": [keys, each once]}                       {"hold": [keys], "ms": how long}"""
        last, trk = said[-1] if said else "", st["trk"]
        at = lambda text: int(re.fullmatch(r"REC STEP (\d+)", text).group(1))
        stands = was["rec"] and st["rec"] and re.fullmatch(r"REC STEP \d+", last)
        if a.kind == "wait":
            ms = a.wait[0] if a.wait[1] == "ms" else round(a.wait[0] * 240000 / st["bpm"])
            return {"said": [last]} if a.held and last else {"hold": a.held, "ms": round(ms * .7)} if a.held else {"wait": ms}
        if stands and a.kind == "turn":
            return {"rec": {}, "to": at(last)}
        if stands and a.kind == "tap":
            n = at(last)                                # (each key's step: the one it was played on, before it moved on)
            steps = [was["rec_step"]] + [at(x) for x in said[:-1]]
            return {"rec": {str(s): k for s, k in zip(steps, a.keys)}, "to": n}
        if a.kind == "turn" and a.knob == "SELECT" and not a.held:
            return {"track": trk}
        if a.kind == "turn" and last:
            # (a held step's value belongs to that step; a page is asked for only where the knob needs it)
            return {**named(said), "track": trk, **({} if a.knob in ("PRESET", "ALGORITHM") or a.held else {"page": st["page_name"]})}
        if not a.held and was["step_mode"] and said and all(re.match(r"STEP \d+ [A-G]", x) for x in said):
            return {"grid": [int(x.split()[1]) for x in said], "track": trk}
        if not a.held and a.keys == ["PLAY"]:
            return {"playing": bool(st["seq_playing"])}
        if not a.held and len(a.keys) == 1 and (m := re.fullmatch(r"PAGE (.*?[A-Z].*?)(?:, \d+ OF \d+)?", last)):
            return {"page": m.group(1)}
        if not a.held and st["trk"] != was["trk"]:
            return {"track": trk}
        if not a.held and re.fullmatch(r"(OCTAVE|PAGE) -?\d+", last):
            return {**named(said), "track": trk}
        if last:
            return {"said": [last] if a.held else said}
        return {"played": a.keys}


def named(said):
    """"VOL D3 42" -> {"heard": "VOL D3", "value": "42"}: a parameter's name (docs/data), else what all the turn's words begin with"""
    words, known = said[-1].split(" "), Tool.names
    n = max((k for k in range(1, len(words)) if " ".join(words[:k]) in known), default=0)
    if not n:
        turns = [x.split(" ") for x in said]
        while len(turns) > 1 and all(len(t) > n for t in turns) and len({t[n] for t in turns}) == 1:
            n += 1
        n = n if 0 < n < len(words) else next((i for i, w in enumerate(words) if re.match(r"[-+]?\d", w)), 1)
    elif len(words) > n + 1 and words[n] in TRACKS:
        n += 1
    return {"heard": " ".join(words[:n]), "value": " ".join(words[n:])}


MACROS = ("MORPH", "FILTER", "SPACE", "HEAT")
MAPPED = {(2, 1): "DJ FILTER", (3, 1): "HALL", (3, 2): "ECHO", (4, 1): "DRIVE", (4, 2): "WARMTH"}      # (a new FM-1's slots: terykons/app/performance.c)


def x_track(page):
    return page not in ("TEMPO", "HALL", "TAPE", "ECHO", "MASTER", "GLUE", "EQ", "GLO", "LIVE", "MAP", "PATTERN", "SONG", "MIXER", "MIDI", "USB", "LINK", "DEMOS")


def grid(img, n=7):
    """a pattern as rows: {track: {length, steps: [[step, notes or "", velocity, length, marks], ..]}}"""
    p = img.patterns().get(n)
    out = {}
    for t in p.tracks if p else ():
        rows = []
        for i in range(t.length):
            s = t.step[i]
            if s.on:
                marks = ([f"x{s.ratchet}"] if s.ratchet > 1 else []) + ([str(s.cond)] if s.cond else []) + ([f"{s.micro:+d}%"] if s.micro else [])
                rows.append([i + 1, "" if t.drum else [note_name(v) for v in s.notes], s.vel, s.len, marks])
        if rows:
            out[t.name] = {"length": t.length, "steps": rows}
    return out


def state(img, on, demos=False):
    """what the emulator needs to stand where a lesson begins: the settings, the patterns (the demos too, if the lesson plays them), the
    user's sounds, the song, packed; the pattern on the screen"""
    pack = lambda b: base64.b64encode(zlib.compress(b, 9)).decode()
    out = {"settings": pack(settings(img.b)), "pattern": on, "files": {}}
    for n in range(1 if demos else USERS[0], 17):
        if d := img.pattern_bytes(n):
            out["files"][str(n - 1)] = pack(d)
    if img.song():
        out["files"][str(SONG_FILE)] = pack(img.song().to_bytes())
    for slot, d in presets(img.b).items():
        out["files"][str(16 + slot)] = pack(d)
    return out


def settings(b):
    """the newest whole copy of the settings in a flash image (base/device/storage.c's header, 32 bytes; the object from 256)"""
    import struct
    best = None
    for at in range(0, len(b), 4096):
        magic, kind, _, seq, size, crc = struct.unpack_from("<IHHIII", b, at)
        if magic == 0x30583058 and kind == OBJ_SETTINGS and zlib.crc32(b[at:at + 28]) == struct.unpack_from("<I", b, at + 28)[0]:
            d = bytes(b[at + 256:at + 256 + size])
            if zlib.crc32(d) == crc and (best is None or seq > best[0]):
                best = (seq, d)
    if not best:
        raise SystemExit("no settings in the simulator's flash")
    return best[1]


def presets(b):
    """{slot from 0: the user's sound} (presets/store.c's log: 256 bytes a record)"""
    import struct
    out = {}
    for at in range(0xE5000, 0xED000, 256):
        if at % 4096 >= 15 * 256:
            continue
        magic, slot, size, seq, crc = struct.unpack_from("<IHHII", b, at)
        if magic == 0x50525332 and size <= 236 and zlib.crc32(b[at:at + 16]) == struct.unpack_from("<I", b, at + 16)[0]:
            d = bytes(b[at + 20:at + 20 + size])
            if zlib.crc32(d) == crc and (slot not in out or seq > out[slot][0]):
                out[slot] = (seq, d)
    return {s: d for s, (_, d) in sorted(out.items())}


# ------------------------------------------------------------------ takes, screens ---
def takes(x):
    """{name: {"after": a step's id, "bars": N, "do": [actions before PLAY], "play": [actions while it plays, "wait N bars" between]}};
    "usb": "S4" records the track's own USB channel in place of the mix, "gain": 12 makes the file so many dB louder (say so in the take's name)"""
    return x.data.get("takes", {})


def recording(x, tool, name, t):
    """one take: the lesson up to a step, stopped, then PLAY recorded -> the 10-channel WAV"""
    bpm = x.data["bpm"]
    s, flash = tool.start(x)
    s = list(s)
    ids = [q["id"] for q in x.steps]
    if t["after"] not in ids and t["after"] != "start":
        raise SystemExit(f"{x.slug}: take {name}: no step {t['after']}")
    tool.run(x)
    playing = 0
    for i, a, _, st in x.done if t["after"] != "start" else ():
        if i > ids.index(t["after"]):
            break
        s += a.script(bpm)
        playing = st["seq_playing"]
    if playing:
        s += Action("PLAY").script(bpm)
    s.append("wait 1500")
    for a in t.get("do", []):
        s += Action(a).script(bpm)
    s += ["wait 1500", "usbwav take.wav", "press PLAY", "wait 60", "release PLAY"]
    clock, at = 60, 0
    for a in t.get("play", []) + [f"wait {t['bars']} bars"]:
        a = Action(a)
        if a.kind == "wait" and a.wait[1] == "bars":
            at = t["bars"] if a.text == f"wait {t['bars']} bars" and a is not None and not t.get("play") else at + a.wait[0]
            to = round(min(at, t["bars"]) * 240000 / bpm) - (60 if at < t["bars"] else 0)
            s.append(f"wait {max(1, to - clock)}")
            clock = max(to, clock + 1)
        else:
            more = a.script(bpm)
            s += more
            for m in more:
                w = m.split()
                clock += int(w[1]) if w[0] == "wait" else abs(int(w[2])) * int(w[3]) if w[0] == "turn" else 0
    s += ["press PLAY", "wait 60", "release PLAY", f"wait {t.get('tail', 1200)}", "usbwavstop"]
    out, text = tool.simulate(f"{x.slug}-take-{name}", s, flash)
    if not (out / "take.wav").exists():
        raise SystemExit(f"{x.slug}: take {name}: nothing recorded\n{text[-800:]}")
    return out / "take.wav"


def audio(x, tool):
    out = []
    AUDIO.mkdir(parents=True, exist_ok=True)
    for name, t in takes(x).items():
        out.append(mp3(recording(x, tool, name, t), AUDIO / f"{x.slug}-{name}.mp3", take=t))
    for name, bars in {n: max(takes(x)[k]["bars"] for k in pair) for pair in x.data.get("compare", []) for n in pair}.items():
        t, bar = takes(x)[name], 240 / x.data["bpm"]
        if t.get("play"):
            raise SystemExit(f"{x.slug}: take {name}: what is compared changes nothing while it plays")
        out.append(mp3(recording(x, tool, name, {**t, "bars": 2 * bars}), AUDIO / f"{x.slug}-{name}-loop.mp3", f",atrim={bars * bar:.6f}:{2 * bars * bar:.6f},asetpts=PTS-STARTPTS", take=t))
    return out


def channels(t):
    """the two of the ten USB channels a take is made of: the mix, or a track's own twice"""
    return (0, 1) if not t.get("usb") else (2 + TRACKS.index(t["usb"]),) * 2


def mp3(wav, f, cut="", take={}):
    a, b = channels(take)
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(wav), "-af", f"pan=stereo|c0=c{a}|c1=c{b}" + (f",volume={take['gain']}dB" if take.get("gain") else "") + cut, "-c:a", "libmp3lame", "-b:a", "160k", "-map_metadata", "-1", str(f)], check=True)
    wav.unlink()
    return f"{f.relative_to(ROOT)}  {f.stat().st_size / 1024:.0f} KB"


def shots(x, tool):
    sys.path.insert(0, str(ROOT / "terykons/site"))
    from gen.site import squeezed                       # (the simulator's PNGs are not compressed: 173 KB -> about 3)
    bpm, names = x.data["bpm"], []
    s, flash = tool.start(x)
    s = list(s)
    for step in x.steps:
        for a in step["acts"]:
            if isinstance(a, str):                      # ("shot", or "shot 1500": after so many ms, a list on the screen gone)
                s += [f"wait {a.split()[1]}"] if len(a.split()) > 1 else []
                s.append(f"shot {step['id']}.png")
                names.append(step["id"])
            else:
                s += a.script(bpm)
    out, _ = tool.simulate(f"{x.slug}-shots", s, flash)
    SCREENS.mkdir(parents=True, exist_ok=True)
    for k, q in enumerate(x.tries):                     # (a try with "shot": STEP: that step's picture is of the try, of what a computer or another FM-1 does to the screen)
        if q.get("shot"):
            tool.run(x)
            ids = [t["id"] for t in x.steps]
            s = list(tool.start(x)[0])
            for i, a, *_ in x.done:
                s += a.script(bpm) if i <= ids.index(q["after"]) else []
            for a in q["acts"]:
                s += a.script(bpm)
            o, _ = tool.simulate(f"{x.slug}-shot{k}", s + [f"shot {q['shot']}.png"], flash)
            (out / f"{q['shot']}.png").write_bytes((o / f"{q['shot']}.png").read_bytes())
            names.append(q["shot"])
    for old in SCREENS.glob(f"{x.slug}-*.png"):
        old.unlink()
    for n in names:
        (SCREENS / f"{x.slug}-{n}.png").write_bytes(squeezed((out / f"{n}.png").read_bytes()))
    return [f"{x.slug}: {len(names)} screens"]


def levels(x, tool):
    sys.path.insert(0, str(ROOT / "terykons/music"))
    import studio
    out = []
    for name, t in takes(x).items():
        wav = recording(x, tool, name, t)
        m = studio.measure(wav, *channels(t))
        out.append(f"{x.slug} {name}{' (USB ' + t['usb'] + ')' if t.get('usb') else ''}: LUFS {m['lufs_i']:.1f}  TP {m['true_peak_db']:.1f}  crest {m['crest_db']:.1f}  corr {m['correlation']:.2f}")
        out.append("   band " + " ".join(f"{b:>6}" for b in studio.BANDS))
        out.append("   mix  " + " ".join(f"{b:6.1f}" for b in m["bands"].values()))
        out.append("   off  " + " ".join(f"{b - r:+5.1f}{'!' if abs(b - r) > f else ' '}" for b, r, f in zip(m["bands"].values(), studio.RECORDS, studio.FAR)))
        for i, k in enumerate(TRACKS):
            q = studio.measure(wav, 2 + i, 2 + i)
            if q["peak_db"] > -90:
                out.append(f"   {k}   " + " ".join(f"{b:6.1f}" for b in q["bands"].values()) + f"   LUFS {q['lufs_i']:6.1f} pk {q['peak_db']:5.1f} cr {q['crest_db']:4.1f}")
        wav.unlink()
    return out


# ------------------------------------------------------------------ the check ---
def words_of(x, tool):
    """the six languages: the same steps, takes, mistakes; no letters of another language; every `WORD` of the screen one the FM-1 has"""
    out, base = [], x.data["text"].get("uk")
    data = {n: json.loads((ROOT / f"docs/data/{n}.json").read_text(encoding="utf-8")) for n in ("params", "engines", "presets", "controls")}
    know = {p["name"] for p in data["params"]["params"]} | {p["page"] for p in data["params"]["params"]} | {e["name"] for e in data["engines"]["engines"]} | \
           {p["name"] for p in data["presets"]["presets"]} | {p["name"] for p in data["controls"]["pages"]} | {k["name"] for p in data["controls"]["pages"] for k in (p["knobs"] if isinstance(p["knobs"], list) else []) if k}
    heard = set()
    y = x
    while y:
        heard |= tool.run(y).vocabulary
        n = y.data.get("from")
        y = tool.all[n] if n is not None else None
    know |= {str(v) for p in data["params"]["params"] for v in (p.get("options") or [])}
    heard = "\n".join(sorted(heard | know | set(x.data.get("screen_words", []))))
    for l in LANGS:
        t = x.data["text"].get(l)
        if not t:
            out.append(f"{x.slug}: no text in {l}")
            continue
        for k in ("title", "short", "goal", "lead", "result", "steps", "mistakes", "more", *(["takes"] if takes(x) else [])):
            if not t.get(k):
                out.append(f"{x.slug} {l}: no {k}")
        ids = [s["id"] for s in x.steps]
        if list(t.get("steps", {})) != ids:
            out.append(f"{x.slug} {l}: steps {list(t.get('steps', {}))}, not {ids}")
        for i, s in t.get("steps", {}).items():
            out += [f"{x.slug} {l}: step {i}: no {k}" for k in ("h", "t") if not s.get(k)]
            if not s.get("pc") and not next((q["acts"] for q in x.steps if q["id"] == i), True):
                out.append(f"{x.slug} {l}: step {i}: nothing to do on the FM-1 and no pc")
            if base and len(s.get("pc", [])) != len(base["steps"].get(i, {}).get("pc", [])):
                out.append(f"{x.slug} {l}: step {i}: pc: another number of lines than in uk")
            if base and bool(s.get("tip")) != bool(base["steps"].get(i, {}).get("tip")):
                out.append(f"{x.slug} {l}: step {i}: a tip in one language only")
        if set(t.get("takes", {})) != set(takes(x)):
            out.append(f"{x.slug} {l}: takes {sorted(t.get('takes', {}))}, not {sorted(takes(x))}")
        if base and len(t.get("need", [])) != len(base.get("need", [])):
            out.append(f"{x.slug} {l}: need: another number of lines than in uk")
        for k in ("mistakes", "more"):
            if base and len(t.get(k, [])) != len(base[k]):
                out.append(f"{x.slug} {l}: {len(t.get(k, []))} {k}, {len(base[k])} in uk")
        flat = json.dumps(t, ensure_ascii=False)
        if l in ("uk", "ru") and (m := re.search("[ыэъё]" if l == "uk" else "[іїєґ]", flat.lower())):
            out.append(f"{x.slug} {l}: a letter of another language: ..{flat[max(0, m.start() - 20):m.end() + 20]}..")
        if l not in ("uk", "ru") and (m := re.search("[а-яіїєґ]", flat.lower())):
            out.append(f"{x.slug} {l}: a letter of another language: ..{flat[max(0, m.start() - 20):m.end() + 20]}..")
        if re.search(r"—|!(?!\[)", re.sub(r"`[^`]*`", "", flat)):
            out.append(f"{x.slug} {l}: a long dash or an exclamation mark (STYLE.md)")
        for w in sorted(set(re.findall(r"`([^`]+)`", flat))):
            if w not in heard:
                out.append(f"{x.slug} {l}: `{w}`: not a word of the FM-1 in this lesson")
        for w in sorted(set(re.findall(r"\[\[([^\]]+)\]\]", flat))):
            for c in re.split(r"\+(?!\+|$)", w):
                if c not in BUTTONS + KNOBS + TRACKS + ("MASTER", "ALGO") and not re.fullmatch(r"W\d+|B\d+|K[1-4]", c):
                    out.append(f"{x.slug} {l}: [[{w}]]: no control {c}")
    return out


def check(x, tool, make=False):
    tool.run(x)
    wrong = list(x.wrong) + words_of(x, tool)
    if make and not x.wrong:
        MADE.mkdir(exist_ok=True)
        (MADE / f"{x.slug}.json").write_text(json.dumps(tool.made(x), ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    elif not x.wrong and (MADE / f"{x.slug}.json").exists():
        if json.loads((MADE / f"{x.slug}.json").read_text(encoding="utf-8")) != json.loads(json.dumps(tool.made(x))):
            wrong.append(f"{x.slug}: made/{x.slug}.json is of another firmware or an older lesson: check --make")
    acts = len(x.done) + len(x.trial)
    return [f"  WRONG {w}" for w in wrong] + [f"{x.slug}: {len(x.steps)} steps, {acts} actions, {len(wrong)} wrong"], len(wrong)


def show(x, tool):
    tool.run(x)
    out, last = [f"== {x.slug}  from {x.data.get('from')}"], None
    for i, a, said, st in x.done:
        if i != last:
            out.append(f"-- {x.steps[i]['id']}")
            last = i
        tail = " | ".join(said)
        out.append(f"   {a.text:44} -> {tail[-90:]:90} {st.get('trk')} {st.get('page_name')} {st.get('engine')} {st.get('preset')} o{st['octave']:+d}{' step' if st['step_mode'] else ''}{' rec' if st['rec'] else ''}{' play' if st['seq_playing'] else ''}")
    out += [f"   tried  {a.text:37} -> {' | '.join(said)[-90:]}" for a, said in x.trial]
    out += [f"  WRONG {w}" for w in x.wrong]
    img = FlashImage.load(x.flash)
    if img.song():
        out.append("   " + img.song().describe().replace("\n", "\n   "))
    for n, k, g in ((n, k, g) for n in USERS for k, g in grid(img, n).items()):
        out.append(f"   P{n} {k} {g['length']}: " + " ".join(f"{s}{'' if not n else ':' + '+'.join(n)}{'' if v == 100 else f'/{v}'}{'' if ln == 1 else f'-{ln}'}{''.join(m)}" for s, n, v, ln, m in g["steps"]))
    return out


def fill(x, tool):
    """the words said put after " = " in the file, line by line: nothing else of it changes"""
    tool.run(x)
    text = x.path.read_text(encoding="utf-8")
    at, n = text.index('"steps"'), 0
    for a, said in [(a, said) for _, a, said, _ in x.done] + x.trial:
        new = a.text.partition(" = ")[0] + (f" = {said[-1]}" if said else "")
        old = json.dumps(a.text, ensure_ascii=False)
        at = text.index(old, at)
        put = json.dumps(new, ensure_ascii=False)
        n += put != old
        text = text[:at] + put + text[at + len(old):]
        at += len(put)
    x.path.write_text(text, encoding="utf-8")
    return [f"{x.slug}: {n} actions written"]


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("what", choices=["show", "fill", "check", "shots", "audio", "levels"])
    a.add_argument("n", nargs="*", type=int)
    a.add_argument("--host", default=os.environ.get("TERYKONS_HOST") or str(ROOT / "terykons/build/host/terykons_host"))
    a.add_argument("--make", action="store_true", help="check: write made/")
    o = a.parse_args()
    tool = Tool(str(Path(o.host).resolve()))
    for n in o.n:
        if n not in tool.all:
            raise SystemExit(f"no lesson {n}")
    some = [tool.all[n] for n in (o.n or sorted(tool.all))]
    job = {"show": show, "fill": fill, "shots": shots, "audio": audio, "levels": levels}.get(o.what) or (lambda x, t: check(x, t, o.make))
    bad = 0
    with ThreadPoolExecutor(4) as ex:
        for r in ex.map(lambda x: job(x, tool), some):
            if o.what == "check":
                r, n = r
                bad += n
            print("\n".join(r))
    if o.what == "check":
        print(f"{len(some)} lessons, {bad} wrong")
    raise SystemExit(1 if bad else 0)


if __name__ == "__main__":
    main()
