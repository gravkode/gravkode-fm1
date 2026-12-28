#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The manual's facts, read out of the firmware: docs/data/engines.json, params.json, presets.json, midi.json,
fm_algorithms.json.

    python3 docs/tools/dump_data.py                 build the reader in a temporary copy, write docs/data/*.json
    python3 docs/tools/dump_data.py --host PATH     and try a dozen knobs in that simulator (terykons_host), as a hand
                                                    would, against what was written: a difference fails
    python3 docs/tools/dump_data.py --check         write nothing; fail if docs/data is not what the firmware says
    --work DIR   keep the copy there and use it again (a second run takes seconds)      --out DIR   write there

How: docs/tools/dump_data.c is compiled as the host simulator's end, one unit with the whole app, by the project's own
base/tools/build.py. It taps the panel's buttons to reach every page, turns every knob to both its ends and notes what
the screen shows, what the turn changed, and what the firmware's tables say (locks, CC, LIVE targets, factory sounds,
6-op patches). The FM algorithms come from a second small program over vendor/plaits/dsp/fm/algorithms.cc. What no
table holds (what a MIDI message does, how an engine makes its sound) is written below, nearly all of it tied to the
source line it stands on: a pattern that must still match, or the run fails and says which. A new line elsewhere can still
make it untrue: read that part again for a release.

Needs: Python 3.11, Pillow (as the firmware's build), a C and a C++ compiler. No network, no FM-1. The tree is not
touched but for docs/data."""
import argparse
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
TOOLS = ROOT / "docs" / "tools"
APP = "terykons/app/"
_text = {}


def die(why):
    raise SystemExit(f"dump_data: {why}")


# ------------------------------------------------------------------ where in the sources ---
def text(file):
    if file not in _text:
        _text[file] = (ROOT / file).read_text(encoding="utf-8")
    return _text[file]


def at(file, pattern, nth=0):
    """FILE:LINE of the pattern's match: a statement here stands on it, so a pattern gone is an error."""
    found = [m.start() for m in re.finditer(pattern, text(file), re.M)]
    if len(found) <= nth:
        die(f"{file}: nothing matches {pattern!r}: the firmware changed, check what rests on it in dump_data.py")
    return f"{file}:{text(file).count(chr(10), 0, found[nth]) + 1}"


# ------------------------------------------------------------------ the firmware's side ---
def python():
    """an interpreter with Pillow: this one, or the .venv of the tree or of its main checkout"""
    main = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                          capture_output=True, text=True).stdout.strip()
    places = [ROOT / ".venv", *([pathlib.Path(main).parent / ".venv"] if main else [])]
    for p in [sys.executable, *(str(d / "bin" / "python") for d in places)]:
        if pathlib.Path(p).exists() and subprocess.run([p, "-c", "import PIL, tomllib"], capture_output=True).returncode == 0:
            return p
    die("no Python with Pillow (the firmware's build needs it): pip install pillow, or uv sync")


def build(work):
    """the tree's copy, the reader compiled into its simulator: the records it writes"""
    skip = shutil.ignore_patterns("build", ".venv", ".claude", ".git", "node_modules", "__pycache__")
    for d in ("terykons", "base"):
        old = work / d
        if old.exists():
            for p in [p for p in old.iterdir() if p.name != "build"]:
                shutil.rmtree(p) if p.is_dir() else p.unlink()
        shutil.copytree(ROOT / d, old, ignore=skip, dirs_exist_ok=True)
    host = work / "base" / "host"
    (host / "plat_host.c").rename(host / "plat_host_real.c")
    shutil.copy(TOOLS / "dump_data.c", host / "dump_data.c")
    (host / "plat_host.c").write_text('#define main host_main_unused\n#include "plat_host_real.c"\n#undef main\n'
                                      '#include "dump_data.c"\n')
    r = subprocess.run([python(), "base/tools/build.py", "terykons", "--host"], cwd=work, capture_output=True, text=True)
    exe = work / "terykons" / "build" / "host" / "terykons_host"
    if r.returncode or not exe.exists():
        die("the reader did not build:\n" + (r.stdout + r.stderr)[-4000:])
    out = work / "raw.jsonl"
    r = subprocess.run([str(exe), str(out)], cwd=work, capture_output=True, text=True)
    if r.returncode:
        die("the reader failed:\n" + (r.stdout + r.stderr)[-4000:])
    rec = {}
    for line in out.read_text(encoding="utf-8").splitlines():
        x = json.loads(line)
        rec.setdefault(x["rec"], []).append(x)
    return rec


FM_CPP = r"""
#include <algorithm>
#include <cstdio>
#define private public
#include "plaits/dsp/fm/algorithms.h"
#undef private
using namespace plaits::fm;
int main() {
  static Algorithms<6> a;
  a.Init();
  for (int i = 0; i < 32; ++i) {
    std::printf("%d", i + 1);
    for (int j = 0; j < 6; ++j) std::printf(" %d", Algorithms<6>::opcodes_[i][j]);
    int n = 0;                       /* the renderers it is compiled to: they cover the six, each one there */
    while (n < 6) {
      const Algorithms<6>::RenderCall& c = a.render_call(i, n);
      if (!c.render_fn || !c.n) break;
      std::printf(" %s%d", n ? "+" : "| ", c.n);
      n += c.n;
    }
    std::printf(" = %d\n", n);
  }
}
"""


def fm_table(work):
    src = work / "fm_table.cpp"
    src.write_text(FM_CPP)
    v = ROOT / "terykons" / "vendor"
    exe = work / "fm_table"
    cmd = [os.environ.get("CXX", "c++"), "-std=c++17", "-O0", "-w", "-DTEST", "-DM_PI=3.14159265358979323846", "-DPLAT_HOST",
           f"-I{v}", f"-I{ROOT / 'base' / 'include'}", f"-I{ROOT / 'terykons'}", str(src), str(v / "plaits/dsp/fm/algorithms.cc"), str(v / "plaits/resources.cc"),
           str(v / "stmlib/dsp/units.cc"), "-o", str(exe)]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        die("the FM table's reader did not build:\n" + r.stderr[-3000:])
    rows = []
    for line in subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines():
        table, calls = line.split(" | ")
        chain, total = calls.split(" = ")
        if total != "6":
            die(f"FM algorithm {table.split()[0]}: its renderers do not cover six operators")
        n, *ops = map(int, table.split())
        rows.append((n, ops, [int(c.lstrip("+")) for c in chain.split()]))
    if len(rows) != 32:
        die("not 32 FM algorithms")
    return rows


# ------------------------------------------------------------------ JSON, short lists on a line ---
def dumps(x, depth=0):
    pad = " " * (depth + 1)
    flat = isinstance(x, (list, tuple)) and all(not isinstance(v, (dict, list, tuple)) for v in x)
    if flat or not isinstance(x, (dict, list, tuple)) or not x:
        return json.dumps(x, ensure_ascii=False)
    if isinstance(x, dict):
        body = [f"{pad}{json.dumps(str(k), ensure_ascii=False)}: {dumps(v, depth + 1)}" for k, v in x.items()]
        return "{\n" + ",\n".join(body) + "\n" + " " * depth + "}"
    return "[\n" + ",\n".join(pad + dumps(v, depth + 1) for v in x) + "\n" + " " * depth + "]"


# ------------------------------------------------------------------ fm_algorithms.json ---
def fm_algorithms(rec, table):
    cc = "terykons/vendor/plaits/dsp/fm/algorithms.cc"
    first = int(at(cc, r"Algorithms<6>::opcodes_\[32\]\[6\]").rsplit(":", 1)[1])
    lines = text(cc).splitlines()
    out = []
    for n, ops, chain in table:
        # a byte an operator, OP6 first (algorithms.h's OpcodeFlags): bits 4-5 where its phase modulation comes from
        # (0 none, 1 or 2 a buffer, 3 the feedback); bits 0-1 where it goes (0 the output, 1 or 2 a buffer); 4 added to
        # what is there; 0x40 its output is the feedback
        buf, into, carriers, tap, fed = {1: [], 2: []}, {}, [], None, None
        for i, o in enumerate(ops):
            op, src, dst = 6 - i, o >> 4 & 3, o & 3
            into[op] = sorted(buf[src]) if src in (1, 2) else []
            if src == 3:
                fed = op
            if o & 0x40:
                tap = op
            if dst:
                buf[dst] = (buf[dst] if o & 4 else []) + [op]
            else:
                carriers.append(op)
        line = first + n                     # (a line an algorithm? found below, by its own bytes)
        mods = [[m, op] for op in range(6, 0, -1) for m in sorted(into[op], reverse=True)]
        # every operator is heard: from the carriers up the whole six are reached
        seen, todo = set(), list(carriers)
        while todo:
            o = todo.pop()
            if o not in seen:
                seen.add(o)
                todo += into[o]
        if len(seen) != 6 or tap is None or fed is None:
            die(f"FM algorithm {n}: read wrong ({sorted(seen)}, feedback {tap} to {fed})")

        def tree(o):
            m = sorted(into[o], reverse=True)
            return f"{'(' + '+'.join(tree(x) for x in m) + ')' if len(m) > 1 else tree(m[0]) if m else ''}{'>' if m else ''}{o}"
        out.append({"algorithm": n, "carriers": sorted(carriers), "modulators": sorted(set(range(1, 7)) - set(carriers)),
                    "modulation": mods, "feedback": {"from": tap, "to": fed},
                    "stacks": [tree(c) for c in sorted(carriers)], "opcodes_op6_to_op1": ops, "renderers": chain, "patches": []})
    del line, lines
    for p in rec["fm_patch"]:
        out[p["algorithm"] - 1]["patches"].append(f"{ENGINE[p['engine']]['name']}: {p['name']}")
    return {
        "about": "The 32 algorithms of the 6-OP FM engines, as the firmware's Plaits code has them. 'modulation': pairs [from, to], "
                 "operator 1..6 as the FM-1's OP pages number them. 'stacks' reads left to right into each carrier: (4+5)>6 is "
                 "4 and 5 both modulating 6, (6>5+4)>3 is 6 into 5, then 5 and 4 into 3. 'feedback': whose output goes back into whose phase (the same operator but in algorithms "
                 "4 and 6). 'patches': the factory patches that use it.",
        "source": [at(cc, r"Algorithms<6>::opcodes_\[32\]\[6\]"), at("terykons/vendor/plaits/dsp/fm/algorithms.h", r"enum OpcodeFlags")],
        "algorithms": out}


# ------------------------------------------------------------------ engines.json ---
E = "terykons/vendor/plaits/dsp/"
SYNTHESIS = {    # how it makes its sound, and the file it does it in (its Render)
    "WAVESHAPING": ("waveshaping: an asymmetric triangle through a waveshaper and a wavefolder", "engine/waveshaping_engine.cc"),
    "FM": ("two-operator FM with feedback", "engine/fm_engine.cc"),
    "VIRTUAL_ANALOG": ("virtual analog: a pulse with hard sync and a variable saw, detuned", "engine/virtual_analog_engine.cc"),
    "MODAL": ("physical model: a bank of resonators (bars, plates, bells) struck or excited by noise", "engine/modal_engine.cc"),
    "GRAIN": ("granular formants: windowed sines restarted by the carrier (VOSIM, Pulsar, Z oscillator)", "engine/grain_engine.cc"),
    "ADDITIVE": ("additive: 24 harmonics and, on AUX, 8 organ harmonics", "engine/additive_engine.cc"),
    "WAVETABLE": ("wavetable: 8 by 8 waves in 8 banks, crossfaded on three axes", "engine/wavetable_engine.cc"),
    "CHORDS": ("four-note chords from one note: divide-down organ to wavetable", "engine/chord_engine.cc"),
    "SPEECH": ("speech: formant vowels, SAM, LPC phonemes and words", "engine/speech_engine.cc"),
    "SWARM": ("a swarm of eight enveloped saws and sines", "engine/swarm_engine.cc"),
    "NOISE": ("clocked noise through two resonant filters", "engine/noise_engine.cc"),
    "PARTICLE": ("random impulses through resonators and a diffuser", "engine/particle_engine.cc"),
    "STRING": ("physical model: a plucked or bowed string (extended Karplus-Strong)", "engine/string_engine.cc"),
    "BASS_DRUM": ("analog bass drum model (bridged T), a second one on AUX", "engine/bass_drum_engine.cc"),
    "SNARE_DRUM": ("analog snare drum model, a second one on AUX", "engine/snare_drum_engine.cc"),
    "HI_HAT": ("metallic hi-hat: six squares and noise through filters, a ring-modulated one on AUX", "engine/hi_hat_engine.cc"),
    "VA_VCF": ("virtual analog with a sub and its own resonant filter", "engine2/virtual_analog_vcf_engine.cc"),
    "PHASE_DISTORTION": ("phase distortion and phase modulation, synced on OUT, free on AUX", "engine2/phase_distortion_engine.cc"),
    "SIX_OP_1": ("six-operator FM, DX7 patches", "engine2/six_op_engine.cc"),
    "SIX_OP_2": ("six-operator FM, DX7 patches", "engine2/six_op_engine.cc"),
    "SIX_OP_3": ("six-operator FM, DX7 patches", "engine2/six_op_engine.cc"),
    "WAVE_TERRAIN": ("wave terrain: an ellipse walked over a surface", "engine2/wave_terrain_engine.cc"),
    "STRING_MACHINE": ("string machine: divide-down chords, a filter and an ensemble, in stereo", "engine2/string_machine_engine.cc"),
    "CHIPTUNE": ("chip sounds: square waves in a chord or an arpeggio, a triangle bass on AUX", "engine2/chiptune_engine.cc"),
    "SYN_KICK": ("synthetic bass drum: a swept sine with drive (Plaits' second model)", "drums/synthetic_bass_drum.h"),
    "SYN_SNARE": ("synthetic snare: two sines and high-passed noise (Plaits' second model)", "drums/synthetic_snare_drum.h"),
    "RING_HAT": ("ring-modulated hi-hat (Plaits' second model)", "drums/hi_hat.h"),
}
MODES = {
    "FREE": "sounds for as long as the note is held; ENV alone shapes it",
    "BOWED": "struck by the note, then kept excited while it is held; rings on by itself once let go",
    "GATE": "struck by the note; its own envelope or its patch's ends it, ENV over it",
}
ENGINE = {}


def engines(rec):
    cpp = "terykons/dsp/grav_plaits.cpp"
    info = re.findall(r'^  /\* (\w+) +\*/ \{ "([^"]+)", +(\w+), +(true|false), +([\d.]+)f, +\{"(\w+)", "(\w+)", "(\w+)"\} \}',
                      text(cpp), re.M)
    if len(info) != len(rec["engine"]):
        die(f"{cpp}: info[] has {len(info)} rows read, the firmware {len(rec['engine'])} engines")
    cost = at(cpp, r"^static const uint8_t ENGINE_COST")
    sounds = {}
    for p in rec["preset"]:
        sounds.setdefault((p["engine"], p["tracks"]), []).append(p)
    pages = {}
    for p in rec["sound_page"]:
        pages.setdefault((p["engine"], p["ctx"]), []).append(p)
    out = []
    for e, (key, name, mode, own, gain, *knobs) in zip(rec["engine"], info):
        if e["enum"] != "GRAV_ENGINE_" + key or e["name"] != name or e["osc"] != knobs:
            die(f"{cpp}: info[{e['id']}] read as {name} {knobs}, the firmware says {e['name']} {e['osc']}")
        synth, drum = e["algo_place_synth"], e["algo_place_drum"]
        kind, src = SYNTHESIS[key]
        x = {"id": e["id"], "enum": e["enum"], "name": name,
             "tracks": "both" if synth and drum else "synth" if synth else "drum", "algo_place": {}}
        if synth:
            x["algo_place"]["synth"] = synth
        if drum:
            x["algo_place"]["drum"] = drum
        x["synthesis"] = kind
        x["notes"] = {"mode": mode, "means": MODES[mode], "own_envelope": own == "true"}
        if key == "SPEECH":
            x["notes"]["remark"] = "a word (a word bank) has an envelope of its own: the voice ends with it"
        x["cost"] = e["cost"]
        x["gain"] = float(gain)
        if "ram" in e:
            x["ram_bytes_host"] = e["ram"]
        if synth:
            x["osc_knobs"] = {f"K{i + 1}": k for i, k in enumerate(knobs)}
            x["osc_defaults"] = [65, 50, 75]
            x["own_controls"] = [{"page": c["page"], "knob": f"K{c['knob']}", "name": c["name"], "kind": c["kind"][3:].lower()}
                                 for c in e.get("controls", [])]
            x["pages"] = [{"place": p["place"], "name": p["name"], "knobs": p["knobs"]} for p in pages[(e["enum"], "synth")]]
            if (e["enum"], "synth, DEEP") in pages:
                x["pages_deep"] = [{"place": p["place"], "name": p["name"], "knobs": p["knobs"]} for p in pages[(e["enum"], "synth, DEEP")]]
            elif e["fm"]:
                x["pages_deep"] = "as 6-OP FM 1's"
        if drum:
            x["drum_kind"] = ["kick", "snare", "hat"][e["drum_kind"]]
            x["drum_pages"] = [{"place": p["place"], "name": p["name"], "knobs": p["knobs"]} for p in pages[(e["enum"], "drum")]]
        x["factory_sounds"] = {}
        banks, bank = bank_names(rec)
        for t in ("synth", "drum"):
            l = [p for p in sounds.get((e["enum"], t), [])]
            if l:
                x["factory_sounds"][t] = {"count": sum(1 for p in l if p["browser"]),
                                          "by_bank": {b: [p["name"] for p in l if p["browser"] and bank(p["id"]) == i] for i, b in enumerate(banks)}}
                if any(not p["browser"] for p in l):
                    x["factory_sounds"][t]["not_in_the_browser"] = [p["name"] for p in l if not p["browser"]]
        if e["fm"]:
            x["patches"] = [{"patch": p["index"] + 1, "name": p["name"], "from_k3": p["k3"], "algorithm": p["algorithm"], "feedback": p["feedback"]}
                            for p in rec["fm_patch"] if p["engine"] == e["enum"]]
        if key == "SPEECH":
            x["k3_banks"] = [{"name": s["bank"], "from_k3": s["k3"], "words": s["words"]} for s in rec["speech"] if s["word_bank"] < 0]
            x["word_bank"] = [{"value": s["word_bank"], "name": s["bank"], "words": s["words"]} for s in rec["speech"] if s["word_bank"] >= 0]
        drums_h = "terykons/dsp/grav_drums.h"
        x["source"] = {"table": at(cpp, rf"^  /\* {key} +\*/ \{{ \""), "cost": cost, "dsp": at(E + src, r"::Render\(|void Render\(")}
        if drum:
            x["source"]["drum_track_dsp"] = at(drums_h, {0: r"class Kick\b", 1: r"class Snare\b", 2: r"class Hat\b"}[e["drum_kind"]])
        out.append(x)
        ENGINE[e["enum"]] = x
    m = rec["meta"][0]
    same = all(f["same"] for f in rec["fm_controls_same"])
    if not same:
        die("the three 6-op engines' controls differ now: params.json counts them once")
    tracks = [{"track": t["name"], "engine": ENGINE[t["engine"]]["name"], "knobs": t["osc"],
               **({"voices": t["voices"]} if "voices" in t else {"tune": t["tune"], "shape": t["shape"], "note": t["note"]})}
              for t in rec["track"]]
    return {
        "about": "Every sound engine, from the firmware's own tables. 'cost': 1 light .. 5 heavy, a guide ALGO's splash shows (measured on "
                 "the simulator against WAVESHAPE's 3). 'gain': the level it is brought to the others with. 'ram_bytes_host': what its "
                 "Init takes of a voice's 16384 bytes, counted in the simulator (8-byte pointers). 'pages': what EDIT shows, in order.",
        "counts": {"engines": m["engines_all"], "synth_tracks": m["engines_synth"], "drum_tracks": sum(1 for e in out if "drum" in e["algo_place"]),
                   "both": sum(1 for e in out if e["tracks"] == "both"), "fm_patches": len(rec["fm_patch"])},
        "polyphony": {"synth_voices_shared_by_S1_S4": m["synth_voices"], "voices_a_drum_track": 1,
                      "source": [at("terykons/synth/synth.h", r"define SYNTH_POLY_VOICES"), at("terykons/synth/synth.h", r"define SYNTH_D_TRACKS")]},
        "new_fm1_tracks": tracks, "engines": out}


# ------------------------------------------------------------------ presets.json ---
def bank_names(rec):
    """the banks' names, and what tells a sound's by its number"""
    h = "terykons/presets/three.h"
    names = re.findall(r"\{ /\* (\w+) \*/", text(h))
    if len(names) != 3:
        die(f"{h}: three banks expected, {names}")
    first = rec["meta"][0]["factory_a_engine"]
    return ["Factory", *names], lambda i: 0 if i < first else None if i == 68 else (i - 69) % 3 + 1


def presets(rec):
    h = "terykons/presets/three.h"
    banks, bank = bank_names(rec)
    m = rec["meta"][0]
    out = []
    for p in rec["preset"]:
        b = bank(p["id"])
        name = p["name"]
        x = {"name": name, "engine": ENGINE[p["engine"]]["name"], "tracks": p["tracks"], "category": p["category"],
             "bank": banks[b] if b is not None else None, "id": p["id"], "in_browser": bool(p["browser"])}
        if b and not re.match(r"[CWI] ", name):
            die(f"{name}: a bank's sound without its letter")
        if p["tracks"] == "drum":
            x["open_hat"] = p["id"] >= 72
            x["knobs"] = {"tune": p["tune"], "decay": p["osc"][1], "tone": p["osc"][0], "k3": p["osc"][2], "shape": p["shape"],
                          "click": p["controls"][2], "color": p["controls"][0], "level": p["controls"][1], "accent": p["controls"][4]}
        else:
            chr_ = p["chr"]
            x["knobs"] = {"osc": p["osc"], "env": p["env"][:3], "sustain": p["env"][3], "curve": p["env"][4], "range": p["env"][5],
                          "lfo": p["lfo"], "filter": p["flt"], "vel": p["vel"], "character_sub_unison": chr_,
                          "tune": p["controls"][0], "level": p["controls"][1], "aux_mix": p["controls"][2]}
            if p["custom_fm"]:
                x["algorithm"] = p["algorithm"]
        out.append(x)
    seen = [p for p in out if p["in_browser"]]

    def count(key, where=seen):
        d = {}
        for p in where:
            d[p[key]] = d.get(p[key], 0) + 1
        return d
    for t in ("synth", "drum"):
        n = next(b["count"] for b in rec["browser"] if b["tracks"] == t)
        if n != sum(1 for p in seen if p["tracks"] == t):
            die(f"the browser lists {n} {t} sounds, {sum(1 for p in seen if p['tracks'] == t)} read")
    return {
        "about": "Every factory sound as the browser (PRESET) lists it, in its order. Knobs as the sound keeps them, 0..100, TUNE 50 = "
                 "no transposition; 'character_sub_unison' in the order of presets.h's PRESET_CHR_*.",
        "counts": {"in_the_browser": len(seen), "synth_tracks": sum(1 for p in seen if p["tracks"] == "synth"),
                   "drum_tracks": sum(1 for p in seen if p["tracks"] == "drum"), "hidden": len(out) - len(seen),
                   "by_bank": count("bank"), "by_category": count("category"),
                   "by_category_synth": count("category", [p for p in seen if p["tracks"] == "synth"]),
                   "by_engine": count("engine")},
        "categories": m["categories"],
        "banks": [{"name": b, "letter": b[0] if i else None, "sounds": sum(1 for p in seen if p["bank"] == b)} for i, b in enumerate(banks)],
        "user_slots": {"count": m["user_slots"], "category": "USER", "pages_of_16": m["user_slots"] // 16,
                       "source": at("terykons/presets/presets.h", r"define PRESET_USERS\b")},
        "source": [at("terykons/presets/presets.c", r"factory\[\w+\]\[\w+\] = "), at(h, r"^static const preset_t three"),
                   at("terykons/presets/presets.c", r"^uint32_t preset_category")],
        "presets": out}


# ------------------------------------------------------------------ params.json ---
SCOPE = {
    "track_sound": "the track's sound: kept in a user sound, a pattern can have its own (PATTERN, SOUND)",
    "track_voices": "how the four voices are shared: a pattern can have its own (PATTERN, SOUND)",
    "mixer": "the mixer: a pattern can have its own (PATTERN, MIXER)",
    "effect": "the effect: a pattern can have its own (PATTERN, EFFECT)",
    "master": "the master chain: a pattern can have its own (PATTERN, EFFECT turned on to +MASTER)",
    "tempo": "the tempo: a pattern can have its own (PATTERN, TEMPO)",
    "pattern": "the pattern",
    "pattern_parts": "the pattern: which parts of the sound are its own",
    "song": "the song",
    "live": "LIVE's knobs: not kept",
    "live_map": "LIVE's map: kept with the settings",
    "random": "RANDOM's dice, EUCLID's round: not kept; what they write is the pattern's",
    "global_settings": "the FM-1's settings",
    "link_settings": "the FM-1's Link and Wi-Fi settings",
    "cursor": "not a value: which one the page's other knobs are of",
    "none": "not kept",
}
# what a pattern can have of its own, as SCOPE says it: these must still match
SCOPE_STANDS_ON = [("terykons/app/pattern_own.c", r'PART_NAME\[PARTS \+ 1u\] = \{"SOUND", "MIXER", "EFFECT", "TEMPO", "MASTER"\}'),
                   ("terykons/app/dials.c", r'all \? "\+MASTER" : its \? "OWN" : "SONG"'),
                   ("terykons/app/own.c", r"define OWN_MASTER_N \(3u \+ BUS_COUNT\)")]
UNITS = {"Hz", "ms", "st", "oct"}
ALIAS = {   # a knob that is another page's, not said so by the page's own table: (page, name) -> (page, name)
    ("PAGE_HOME", "TEMPO"): ("PAGE_TEMPO", "TEMPO"), ("PAGE_HOME", "SWING"): ("PAGE_TEMPO", "SWING"),
    ("PAGE_HOME", "LENGTH"): ("PAGE_TEMPO", "LENGTH"), ("PAGE_HOME", "SPEED"): ("PAGE_TEMPO", "SPEED"),
    ("PAGE_MIXER", "RETURN"): ("PAGE_FX_HALL", "AMOUNT"),
    ("PAGE_SC_TIME", "RELEASE"): ("PAGE_SC", "RELEASE"), ("PAGE_SC_TIME", "DEPTH"): ("PAGE_SC", "DEPTH"),
}


def modulation():
    """what moves a knob's value while it sounds, besides locks, CC and LIVE: (page, slot, track group) -> who"""
    r = APP + "render.c"
    lfo = {"TIMBRE": at(r, r"timbre \+= lfo_value \* 0\.5f"), "MORPH": at(r, r"morph \+= lfo_value \* 0\.5f"),
           "PITCH": at(r, r"lfo_dest == 2u \? lfo_value \* 2\.0f"), "CUTOFF": at(r, r"lfo_on \? lfo_value \* 48\.0f")}
    return {
        ("PAGE_OSC", 0, "synth"): [{"by": "LFO, DEST TIMBRE", "reach": "+-50 of 100 at DEPTH 100", "source": lfo["TIMBRE"]}],
        ("PAGE_OSC", 1, "synth"): [{"by": "LFO, DEST MORPH", "reach": "+-50 of 100 at DEPTH 100", "source": lfo["MORPH"]}],
        ("PAGE_OUTPUT", 0, "synth"): [
            {"by": "LFO, DEST PITCH", "reach": "+-2 semitones at DEPTH 100", "source": lfo["PITCH"]},
            {"by": "MIDI pitch bend", "reach": "+-2 semitones", "source": at(APP + "midi.c", r"define MIDI_BEND")}],
        ("PAGE_OSC", 0, "drum"): [{"by": "MIDI pitch bend", "reach": "+-2 semitones", "source": at(APP + "midi.c", r"define MIDI_BEND")}],
        ("PAGE_FILTER", 0, "synth"): [
            {"by": "LFO, DEST CUTOFF", "reach": "+-4 octaves at DEPTH 100", "source": lfo["CUTOFF"]},
            {"by": "FLT MOD, ENV AMT", "reach": "+-8 octaves at 50, with ENV", "source": at(r, r"flt_env = \(float\)env \* 1\.92f")},
            {"by": "FLT MOD, KEY TRACK", "reach": "100: an octave an octave", "source": at(r, r"flt_key = \(float\)key")},
            {"by": "FLT MOD, VEL", "reach": "up to 4 octaves down for a soft note", "source": at(r, r"flt_vel = vel \* 0\.48f")},
            {"by": "key and MIDI pressure", "reach": "up to 2 octaves up", "source": at(r, r"24\.0f \* midi_pressure")}],
    }


def remarks():
    """what a knob's numbers mean, where the screen does not say it: page -> name -> (words, source)"""
    r, k = APP + "render.c", APP + "knobs.c"
    return {
        "MOD": {"LFO RATE": ("0.05 .. 20 Hz", at(r, r"0\.05f \+ ram_lockedf"))},
        "ENV 2": {"RANGE": ("SHORT: every time a tenth", at(r, r"\? 0\.1f : 1\.0f;"))},
        "FILTER": {"RESONANCE": ("Q 0.5 .. 32", at(r, r"RESONANCE 0\.\.100: Q 0\.5")),
                   "CUTOFF": ("at 100 with LP, no ENV AMT, KEY TRACK, VEL and no LFO on it the filter is not run", at(r, r"type != 0 \|\| cutf < 100"))},
        "MIXER FILTER": {"RESONANCE": ("Q 0.5 .. 8", at(r, r"mix_damp = "))},
        "MIXER": {"VOL": ("squared: 50 is a quarter, -12 dB", at(r, r"vol \* vol \* 0\.0001f"))},
        "UNISON": {"UNISON": ("no more than the track's VOICES; turned on with DETUNE at 0 it sets DETUNE to 40", at(k, r"trk_chr\[track_sel\]\[PRESET_CHR_DETUNE\] = UNISON_DETUNE")),
                   "DETUNE": ("the outer voices up to 50 cents, by its square", at(r, r"detune = 0\.5f \* dt \* dt"))},
        "OUTPUT": {"AUX MIX": ("from the engine's OUT to its AUX, its other output", at("terykons/dsp/grav_plaits.cpp", r"in->controls->aux \* 0\.01f"))},
        "STEP": {"SLIDE": ("in steps: the knobs the step locks glide there", at(r, r"case SEQ_EV_LOCK"))},
    }


def shown(values):
    """a knob's values: a list if it is short, else its ends, its step or some places between"""
    seen = [v for i, v in enumerate(values) if not i or v != values[i - 1]]
    if len(seen) <= 40 and not all(re.fullmatch(r"[+-]?\d+", v) for v in seen) or len(seen) <= 6:
        r = {"options": seen}
        if len(values) != len(seen):
            r["detents"] = len(values)
        return r, (", ".join(seen) if len(seen) <= 8 else f"{seen[0]} .. {seen[-1]}")
    auto = seen[0] == "AUTO"
    v = values[1:] if auto else values
    r = {"range": {"from": v[0], "to": v[-1], "values": len(v)}}
    num = [re.match(r"[+-]?\d+(\.\d+)?", s) for s in v]
    nums = [float(m[0]) for m in num] if all(num) else None
    steps = {round(b - a, 3) for a, b in zip(nums, nums[1:])} if nums else set()
    same = len({re.sub(r"[+-]?\d+(\.\d+)?", "", s, count=1) for s in v}) == 1
    if len(steps) == 1 and same:
        r["range"]["step"] = steps.pop()
    else:
        r["range"]["at_each_tenth"] = [v[round(i * (len(v) - 1) / 10)] for i in range(11)]
    if auto:
        r["also"] = ["AUTO"]
    return r, ("AUTO, " if auto else "") + f"{v[0]} .. {v[-1]}"


def params(rec):
    v = APP + "voices.c"
    controls = "terykons/sound/controls.c"
    mod = modulation()
    presses, by_engine = {}, {}
    for p in rec["page"]:
        presses.setdefault(p["page"], {})["drum" if p["track"] >= 4 else "synth"] = p["presses"]
    for p in rec["sound_page"]:
        by_engine.setdefault((p["page"] if p["page"] != "PAGE_SOUND" else p["name"], p["ctx"]), {})[p["engine"]] = p["presses"]

    def unique(page_id, page_name, t):
        if page_id == "PAGE_MIX_FLT":
            return "MIXER FILTER"            # (the screen says FILTER on both: a sound's and the mixer's)
        return re.sub(r"\bOP \d\b", "OP n", page_name)

    def source(x):
        if x["how"].startswith("step"):
            return at(APP + "steps.c", r"^static void step_time_turn" if x["name"] in ("MICRO", "RATCHET") else r"^static void step_turn")
        p = x["page"]
        if p == "PAGE_SOUND":
            q = re.escape(x["name"])
            if ENGINE[x["engine"]].get("patches") and x["name"] != "OP":
                return at(controls, rf'\{{"{q}",{x["control_offset"] if x["control_offset"] >= 126 and x["control_offset"] != 155 else r"[0-9]+"},')
            return at(APP + "dials.c", r'"OP"') if x["name"] == "OP" else at(controls, rf'\("{q}"')
        if p in ("PAGE_LIVE", "PAGE_MAP"):
            return at(APP + "live_controls.c", r"^static void perf_turn")
        if p == "PAGE_DEBUG":
            return at(APP + "buttons.c", r"^static void debug_turn")
        if p == "PAGE_OSC":
            return at("terykons/dsp/grav_plaits.cpp", rf"^  /\* {x['engine'][12:]} +\*/ \{{ \"") if x["ctx"] != "drum" else at(APP + "params.c", r'"TUNE"')
        row = {"PAGE_MOD": 1, "PAGE_ENV": 2, "PAGE_GLO": 3, "PAGE_FX_HALL": 4, "PAGE_FX_TAPE": 5, "PAGE_FX_ECHO": 6, "PAGE_HOME": 8, "PAGE_SHAPE": 9}
        if p in row:
            line = int(at(v, r"^static const char \*const PARAM_NAME").rsplit(":", 1)[1])
            return f"{v}:{line + 1 + row[p]}"
        if p == "PAGE_OUTPUT":
            return at(APP + "params.c", rf'"{x["name"]}"')
        if p == "PAGE_RANDOM":
            return at(APP + "random.c", r"^static void random_turn")
        if p == "PAGE_EUCLID":
            return at(APP + "random.c", r"^static void euclid_turn")
        if p == "PAGE_KEYS":
            return at(APP + "keys_page.c", r"^static void keys_turn")
        if p == "PAGE_PATTERN":
            return at(APP + "pattern_own.c", rf'"{x["name"]}"')
        return at(v, rf"^    \[{p}\] = ")

    out, index = [], {}
    pages = {}
    remark = remarks()

    def add(x):
        t = "drum" if x["track"] >= 4 else "synth"
        held = x["how"] if x["how"] != "page" and not x["how"].startswith("HOME + SEL") else None
        name = x["name"] or x["label"]
        vals = x["values"] if any(x["values"]) else [s.split(":")[0] if s.endswith("RESTART") else s for s in x["said"]]
        if len(vals) == 1 and x["page"] in ("PAGE_PAN", "PAGE_GLO"):
            return None                      # (a drum track: no WIDTH, no VOICES)
        if held and held.startswith("step") and x["knob"] == 0:
            return "COND by ALGO"
        info, short = shown(vals)
        engine_page = x["page"] in ("PAGE_OSC", "PAGE_SOUND", "PAGE_SHAPE", "PAGE_CLICK")
        page = "STEP" if held else unique(x["page"], x["page_name"], t)
        unit = x["hint"] if x["hint"] in UNITS else None
        note = x["hint"] if x["hint"] and not unit else None
        fm = bool(ENGINE[x["engine"]].get("patches")) and x["page"] == "PAGE_SOUND"
        key = (page, name, x["knob"] if engine_page else 0, t if engine_page or x["page"] == "PAGE_OUTPUT" else "",
               ("fm" if fm else x["engine"] if t == "synth" else "") if engine_page else "")
        if key in index:
            p = index[key]
            if engine_page and not fm and x["engine"] not in p["_engines"]:
                p["_engines"].append(x["engine"])
            if t not in p["_tracks"]:
                p["_tracks"].append(t)
            if (info, name) != (p["_info"], p["name"]):
                die(f"{page} {name}: {info} and {p['_info']}")
            if x.get("live_target") and not p["live_target"]:
                p["live_target"] = x["live_target"]
            return p
        p = {"id": "", "page": page, "page_shown": "" if held else x["page_name"], "knob": f"K{x['knob']}", "name": name,
             "_tracks": [t], "_engines": [x["engine"]] if engine_page else [], "_info": info, "_x": x, "_t": t, "_held": held, "_fm": fm}
        p["shown"] = short + (f" {unit}" if unit else "")
        p.update(info)
        p["unit"] = unit
        p["default"] = x["default"] if x["default"] or x["page"] == "PAGE_SONG" else None
        if held and held.startswith("step"):
            p["default"] = {"NOTE": "the note played", "VELOCITY": "100"}.get(name, p["default"])
        if fm and name != "OP":
            p["default"] = "the patch's"
        p["note"] = note
        p["lock"] = x["lock"]
        p["midi_cc"] = x["cc"] if x["cc"] >= 0 else None
        p["live_target"] = x.get("live_target")
        slot = x["own_slot"]
        p["modulated_by"] = mod.get((x["own_page"], slot, t), []) if not held else []
        p["belongs_to"] = x["scope"]
        p["also_on"] = []
        p["source"] = source(x)
        index[key] = p
        out.append(p)
        return p

    # first every knob on its own page, then those that are another page's
    late = []
    for x in rec["knob"]:
        a = ALIAS.get((x["page"], x["name"])) if x["how"] == "page" else None
        if x["how"] == "SEQ" or (x["page"], x["label"]) in (("PAGE_DEMOS", "DEMOS"), ("PAGE_DEBUG", "DEBUG")):
            continue                         # (not a value: ACTIONS)
        if a or (x["own_page"] != x["page"] and x["how"] == "page") or (x["how"] == "step" and x["knob"] == 0):
            late.append((x, a))
            continue
        p = add(x)
        if p and x["how"] == "page":
            pages.setdefault((p["page"], x["page"], "drum" if x["track"] >= 4 else "synth", ENGINE[x["engine"]]["name"] if x["page"] in ("PAGE_OSC", "PAGE_SOUND", "PAGE_SHAPE", "PAGE_CLICK") else None), {})[f"K{x['knob']}"] = p
    for x, a in late:
        t = "drum" if x["track"] >= 4 else "synth"
        if x["how"] == "step":
            q = [p for p in out if p["_held"] == "step + EDIT" and p["name"] == "COND"]
            where = "STEP, ALGO"
        elif a:
            q = [p for p in out if (p["_x"]["page"], p["name"]) == a]
        else:
            want = x["name"] if x["name"] not in ("HALL", "SUB", "ENV AMT") else {"HALL": "AMOUNT", "SUB": "LEVEL", "ENV AMT": "ENV AMT"}[x["name"]]
            q = [p for p in out if p["_x"]["page"] == x["own_page"] and p["name"] == want and p["_x"]["own_slot"] == x["own_slot"] and
                 (t in p["_tracks"])]
        if len(q) != 1:
            die(f"{x['page']} K{x['knob']} {x['name']}: {len(q)} parameters it could be")
        if x["how"] == "page":
            where = f"{unique(x['page'], x['page_name'], t)}, K{x['knob']}"
            if x["name"] != q[0]["name"]:
                where += f" ({x['name']})"
            if x["page"] != "PAGE_GLO" and x["name"] != "VOICES" and q[0]["default"] not in (x["default"].rstrip("%"), x["default"], None) and x["engine"] in (q[0]["_x"]["engine"],):
                die(f"{x['page']} {x['name']}: default {x['default']}, {q[0]['default']} on its own page")
            pages.setdefault((unique(x["page"], x["page_name"], t), x["page"], t, ENGINE[x["engine"]]["name"] if x["page"] in ("PAGE_OSC", "PAGE_SOUND", "PAGE_SHAPE", "PAGE_CLICK") else None), {})[f"K{x['knob']}"] = q[0]
        if where not in q[0]["also_on"]:
            q[0]["also_on"].append(where)

    drums = {t["name"]: t for t in rec["track"] if t["track"] >= 4}
    ids = set()
    for p in out:
        x, t = p.pop("_x"), p.pop("_t")
        held, fm = p.pop("_held"), p.pop("_fm")
        es, tracks = p.pop("_engines"), p.pop("_tracks")
        p.pop("_info")
        if x["page"] in ("PAGE_LIVE", "PAGE_MAP", "PAGE_LINK", "PAGE_DEBUG", "PAGE_SCREEN", "PAGE_BLE", "PAGE_PATTERN",
                         "PAGE_SONG", "PAGE_MASTER", "PAGE_GLUE", "PAGE_EQ") or x["scope"] in ("effect", "global_settings", "tempo", "song"):
            tracks = [] if p["name"] != "CHANNEL" else tracks
        names = [ENGINE[e]["name"] for e in es] if not fm else [e["name"] for e in ENGINE.values() if e.get("patches")]
        where = x["page"] if x["page"] != "PAGE_SOUND" else x["page_name"]
        # the way there: its button, how many presses from power-on (EDIT and the engines' pages: their place)
        if held:
            reach = {"button": "SEQ", "how": "SEQ, then hold the step's white key" + (" and EDIT" if "EDIT" in held else "")}
        elif x["how"].startswith("HOME + SEL"):
            reach = {"button": "HOME + SEL", "how": "hold HOME, press SEL" + ("; then white key 4" if "key 4" in x["how"] else "")}
        elif x["button"] == "EDIT":
            n = {c: by_engine[(where, c)] for c in ("synth", "synth, DEEP", "drum") if (where, c) in by_engine and (c == "drum") == (t == "drum")}
            each = {ENGINE[e]["name"] + (" (DEEP)" if "DEEP" in c else ""): k for c, d in n.items() for e, k in d.items() if not names or ENGINE[e]["name"] in names}
            reach = {"button": "EDIT", "presses": next(iter(each.values())) if len(set(each.values())) == 1 else each}
        else:
            n = presses[x["page"]]
            reach = {"button": x["button"], "presses": n["drum"] if tracks == ["drum"] else n.get("synth", n.get("drum"))}
            if tracks not in (["synth"], ["drum"]) and n.get("drum", reach["presses"]) != reach["presses"]:
                reach["presses_on_a_drum_track"] = n["drum"]
        if t == "drum" and x["page"] in ("PAGE_OSC", "PAGE_SHAPE", "PAGE_CLICK"):
            k = x["own_slot"]
            pick = {"PAGE_OSC": lambda d: [f"{(d['tune'] - 50) / 2:+g}", d["osc"][1], d["osc"][0]][k], "PAGE_SHAPE": lambda d: d["shape"][k],
                    "PAGE_CLICK": lambda d: d["osc"][2] if k == 2 else None}[x["page"]]
            d = {n: pick(v2) for n, v2 in drums.items() if v2["engine"] in es}
            if d and any(a is not None for a in d.values()):
                p["default_by_track"] = d
                if x["page"] == "PAGE_SHAPE":    # (ALGO turned to another drum: this, whatever the kit had)
                    p["default_of_a_new_drum"] = [75, 75, 0][k] if names[0].endswith("KICK") else [75, 0, 100][k]
                    p["default_of_a_new_drum_source"] = at(APP + "knobs.c", r"initial\[2\]\[3\] = \{\{75,75,0\}, \{75,0,100\}\}")
        q = {"id": "", "page": p["page"], "page_shown": p["page_shown"], "reach": reach, "knob": p["knob"], "name": p["name"],
             "tracks": "all" if not tracks and not es else "both" if len(tracks) == 2 else tracks[0], "engines": names or None,
             "operators": 6 if fm and p["page"].startswith("OP n") else None}
        if not tracks and not es:
            q["tracks"] = None               # (the FM-1's, not a track's)
        if x.get("control_kind") and not fm:
            q["about_auto"] = "AUTO follows the OSC knobs (Plaits as it was)"
        q.update({k: v2 for k, v2 in p.items() if k not in q or k == "name"})
        if q["live_target"]:
            q["live_target"] = re.sub(r"^[SD]\d ", "", q["live_target"])
        if p["name"] == "CHANNEL":
            q["default_by_track"] = {t2["name"]: t2["midi_channel"] for t2 in rec["track"]}
        by = q.get("default_by_track")
        if by and len(set(by.values())) > 1:
            q["default_shown"] = ", ".join(f"{t2} {v2}" for t2, v2 in by.items())
        elif by:
            q["default_shown"] = q["default"] = str(next(iter(by.values())))
        if p["name"] == "MOVE":              # (the probe's song has three rows)
            for k in ("options", "range", "default"):
                q.pop(k, None)
            q["shown"] = "the row, up or down"
        for k, (what, src) in remark.get(p["page"], {}).items():
            if k == p["name"]:
                q["remark"], q["remark_source"] = what, src
        prefix = {"synth": "synth", "drum": "drum"}.get(q["tracks"], "") if es or x["page"] == "PAGE_OUTPUT" else ""
        base = "-".join(re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-") for s in
                        (prefix, names[0] if es and t == "synth" and not fm else "6op" if fm else "", q["page"], q["name"]) if s)
        i = base if base not in ids else f"{base}-{q['knob'].lower()}"
        if i in ids:
            die(f"two parameters called {i}")
        ids.add(i)
        q["id"] = i
        p.clear()
        p.update({k: v2 for k, v2 in q.items() if v2 not in (None, []) or k in ("lock", "midi_cc", "live_target", "tracks")})

    plist = []
    for (page, pid, t, e), k in pages.items():
        plist.append({"page": page, "tracks": t, **({"engine": e} if e else {}), "knobs": {n: k[n]["id"] for n in sorted(k)}})
    same = {}
    merged = []
    for p in plist:                          # (a page alike on both groups: once)
        key = (p["page"], p.get("engine"), json.dumps(p["knobs"]))
        if key in same and p["tracks"] != same[key]["tracks"]:
            same[key]["tracks"] = "both"
        elif key not in same:
            same[key] = p
            merged.append(p)
    ways = {(unique(x["page"], x["name"], ""), "drum" if x["track"] >= 4 else "synth"): x for x in rec["page"]}
    for p in merged:
        w = ways.get((p["page"], "drum" if p["tracks"] == "drum" else "synth"))
        if w:
            hand = {"button": "HOME + SEL"} if w["page"] in ("PAGE_LIVE", "PAGE_MAP") else {"button": w["button"], "presses": w["presses"]}
            hand["place"], hand["of"] = w["tab"] + 1, w["tabs"]
        else:
            hand = {"button": "SEQ, a step held"} if p["page"] == "STEP" else {"button": "EDIT"}
        k = p.pop("knobs")
        p.update(hand)
        p["knobs"] = k
    if "USB" not in {p["page"] for p in merged}:   # (a page to read: no knob of its own)
        w = ways[("USB", "synth")]
        merged.append({"page": "USB", "tracks": "both", "button": w["button"], "presses": w["presses"], "place": w["tab"] + 1, "of": w["tabs"], "knobs": {}})
    engine_own = [p for p in out if p.get("engines")]
    drum_own = [p for p in engine_own if p["tracks"] == "drum"]
    fm_own = [p for p in engine_own if p["id"].startswith("synth-6op")]
    m = rec["meta"][0]
    mc = APP + "midi.c"
    actions = [
        {"how": "ALGO", "does": "the track's engine: 24 on S1-S4, 6 on D1-D4; round at the ends", "source": at(APP + "knobs.c", r"^static void algo_turn")},
        {"how": "PRESET", "does": "the sound browser, and the next sound in it", "source": at(APP + "browser.c", r"^static void preset_turn")},
        {"how": "SELECT", "does": "the track, S1..S4, D1..D4", "source": at(APP + "knobs.c", r"k == EN_SELECT")},
        {"how": "HOME held + K4", "does": "the pattern, 1..16", "source": at(APP + "knobs.c", r"^/\* HOME \+ K4 is the only pattern shortcut")},
        {"how": "SEQ held + K2", "does": "SWING ALL: every track's swing", "source": at(APP + "steps.c", r'"SWING ALL"')},
        {"how": "SEQ held + K3", "does": "the track doubled (its steps copied) or halved, 1..64", "source": at(APP + "steps.c", r"^static \w+ seq_turn")},
        {"how": "EDIT held + K4, a 6-OP FM engine", "does": "right DEEP (18 pages), left QUICK (9)", "source": at(APP + "knobs.c", r"ui\.fm_deep\[track_sel\] = ")},
        {"how": "DEMOS, K1 LOAD", "does": "what PICK chose, the demos or a style's song, into the empty patterns", "source": at(v, r"\[PAGE_DEMOS\] = ")},
        {"how": "DEMOS, K2 PICK", "does": "what LOAD loads: all the demos, or one style's song", "source": at(v, r"\[PAGE_DEMOS\] = ")},
        {"how": "DEMOS, K3 UPDATE", "does": "the new demos over the old, untouched ones", "source": at(v, r"\[PAGE_DEMOS\] = ")},
        {"how": "DEBUG, K2", "does": "the page's counts reset", "source": at(APP + "buttons.c", r'app_say\("DEBUG", "RESET"\)')},
    ]
    return {
        "about": "Every value a knob sets. 'page' is the name on the screen (MIXER FILTER: the mixer's FILTER page, called FILTER there too; OP n: "
                 "the operator OP selects). 'shown' in short, 'options' or 'range' in full. 'default': a new FM-1 without the demos "
                 "(the demos a new one starts with bring their own). 'lock': a step can have its own value. 'live_target': LIVE's MAP "
                 "can send a macro to it. 'also_on': the same value under another page's knob. An engine's own control stands at AUTO: "
                 "right from there starts at 51 (0 for a list), left at 49 (the last one); under its lowest value is AUTO again. "
                 "'presses' count from power-on; a button then opens the page of its group shown last.",
        "counts": {"parameters": len(out), "not_an_engines_own": len(out) - len(engine_own), "engines_own": len(engine_own),
                   "of_them_osc_and_extra_pages": len(engine_own) - len(fm_own) - len(drum_own), "of_them_6op_fm": len(fm_own), "of_them_drums": len(drum_own),
                   "lockable": sum(1 for p in out if p["lock"]), "with_a_cc": sum(1 for p in out if p["midi_cc"] is not None),
                   "live_targets_in_the_map": len(m["live_targets"])},
        "limits": {"patterns": m["patterns"], "steps": m["steps"], "notes_a_step": m["step_notes"], "locks_a_pattern": m["locks"],
                   "step_sounds_a_pattern": m["step_sounds"], "song_rows": m["song_rows"], "song_repeats": m["song_repeats"],
                   "source": [at("terykons/seq/seq.h", r"define SEQ_STEPS\b"), at("terykons/seq/seq.h", r"define SEQ_LOCKS\b"), at(v, r"define STEP_SOUNDS\b")]},
        "belongs_to": SCOPE,
        "belongs_to_source": [at(f, p) for f, p in SCOPE_STANDS_ON],
        "live": {"targets": m["live_targets"], "routes_of_a_new_fm1": m["live_routes"], "source": at(APP + "performance.c", r"^static void perf_defaults")},
        "actions": actions, "pages": merged, "params": out,
        "defaults_source": [at(APP + "settings.c", r"^static void settings_defaults"), at(mc, r"define MIDI_CC_SLOTS")]}


# ------------------------------------------------------------------ midi.json ---
def midi(rec, pars):
    c, k, r, p = APP + "midi.c", APP + "keys.c", APP + "render.c", "base/include/plat.h"
    by_lock = {}
    for x in pars["params"]:
        if x["lock"]:
            for t in ("synth", "drum") if x["tracks"] == "both" else (x["tracks"],):
                by_lock.setdefault((x["lock"], t), set()).add((x["page"], x["name"], x["id"]) if not x.get("engines") or t == "drum"
                                                              else (x["page"], {"OSC0": "K1", "OSC1": "K2", "OSC2": "K3"}[x["lock"]], None))
    cc = {}
    for x in rec["cc"]:
        d = cc.setdefault(x["cc"], {"cc": x["cc"], "synth_tracks": None, "drum_tracks": None})
        if x["lock"]:
            if x["set"] != [0, 50, 100]:
                die(f"CC {x['cc']}: 0, 64, 127 set {x['set']}")
            (page, name, pid), = by_lock[(x["lock"], x["tracks"])]
            d[x["tracks"] + "_tracks"] = {"page": page, "name": name, **({"param": pid} if pid else {})}
    where = at(c, r"^static uint32_t midi_in_tracks")
    note = {"message": "note on, note off", "bytes": "9n, 8n"}
    return {
        "about": "MIDI as the firmware takes and sends it. The CC map was tried through the simulator's MIDI input: 0, 64 and 127 set 0, 50 and 100.",
        "ports": [
            {"port": "USB", "in": True, "out": True, "sysex": True, "source": at(p, r"^enum \{ PORT_USB, PORT_BLE, PORT_TRS")},
            {"port": "Bluetooth", "in": True, "out": True, "when": "GLO, BT: BLUETOOTH ON (a new FM-1: OFF)", "source": at(APP + "ble.c", r"^int app_ble_on")},
            {"port": "TRS jack", "in": True, "out": False, "remark": "MIDI in only: the FM-1 has no MIDI out jack; SysEx ignored",
             "source": at("base/device/midi_uart.c", r"MIDI IN on the TRS jack")}],
        "channels": {"in": {"SELECTED": "any channel plays the track selected (a new FM-1)",
                            "CHANNELS": "a channel plays every track set to it; one no track has plays the track selected"},
                     "a_new_fm1": {t["name"]: t["midi_channel"] for t in rec["track"]}, "off": "a track can be OFF: it sends nothing",
                     "source": [where, at(APP + "settings.c", r"midi_ch\[")]},
        "cc_in": {"value": "0..127 to the knob's 0..100: (v * 100 + 63) / 127", "remembered": "as a turn of the knob; recording live, on the track "
                  "selected, as a lock on the step playing", "source": [at(c, r"^static const uint8_t MIDI_CC_NUM"), at(APP + "cc.c", r"cc_param\(")],
                  "map": [cc[n] for n in sorted(cc)]},
        "other_cc_in": [
            {"cc": 64, "does": "sustain pedal: down at 64 and over, the notes let go under it held", "source": at(c, r"d1 == 64u")},
            {"cc": 120, "does": "all sound off: the channel's notes let go", "source": at(c, r"d1 == 120u")},
            {"cc": 121, "does": "reset all controllers: bend, pressure and pedal at rest", "source": at(c, r"d1 == 121u")},
            {"cc": 123, "does": "all notes off: the channel's notes let go", "source": at(c, r"d1 == 123u")}],
        "messages_in": [
            {**note, "does": "plays, with its velocity; recorded while REC is on and the pattern plays", "source": at(c, r"== 0x90u && d2")},
            {"message": "polyphonic pressure", "bytes": "An", "does": "opens that note's filter, up to 2 octaves (S1-S4)", "source": at(c, r"== 0xA0u")},
            {"message": "channel pressure", "bytes": "Dn", "does": "opens the track's filter, up to 2 octaves (S1-S4)", "source": at(c, r"== 0xD0u")},
            {"message": "pitch bend", "bytes": "En", "does": "+-2 semitones", "source": at(c, r"== 0xE0u")},
            {"message": "program change", "bytes": "Cn", "does": "0..15, any channel: pattern 1..16", "source": at(APP + "patterns.c", r"if \(midi_program\)")},
            {"message": "clock, start, continue, stop", "bytes": "F8, FA, FB, FC", "does": "lead the sequencer with CLOCK IN or IN+OUT, unless Ableton Link leads",
             "source": at(c, r"st == 0xF8u \|\| st == 0xFAu")}],
        "messages_out": [
            {**note, "when": "the keys and the sequencer, on the track's channel; an arp's notes as it plays them", "source": [at(k, r"plat_midi_send\(0x09u"), at(r, r"plat_midi_send\(0x09u")]},
            {"message": "polyphonic pressure", "bytes": "An", "when": "a key held and pressed harder", "source": at(k, r"plat_midi_send\(0x0Au")},
            {"message": "clock, start, stop", "bytes": "F8, FA, FC", "when": "CLOCK OUT or IN+OUT, while it plays; 24 clocks a quarter note", "source": at(r, r"0xF8u : e->type == SEQ_EV_START")}],
        "never_sent": ["control changes", "pitch bend", "program change", "channel pressure", "song position"],
        "out_ports": {"to": ["USB", "Bluetooth"], "source": at(APP + "state.c", r"define MIDI_OUT\b")},
        "settings": {"CLOCK": next(x["options"] for x in pars["params"] if x["id"] == "midi-clock"), "default": next(x["default"] for x in pars["params"] if x["id"] == "midi-clock")},
        "sysex": [
            {"id": "F0 7D 47 44", "port": "USB", "does": "DEBUG's figures, read only", "source": at(APP + "frame.c", r"^int app_sysex")},
            {"id": "F0 7D 53 52", "port": "USB", "does": "the screen reader: what the screen says, as text", "source": at("base/device/announce.c", r"SysEx over USB-MIDI, F0 7D 53 52")},
            {"id": "F0 7D 4C 43", "port": "USB", "does": "remote control: buttons, keys and knobs from the computer", "source": at("base/device/main_fm1.c", r"remote control: F0 7D 4C 43")},
            {"id": "F0 7D 4C 57", "port": "USB", "does": "Wi-Fi networks given from the site", "source": at("base/device/main_fm1.c", r"F0 7D 4C 57 \(\"LW\"\)")},
            {"id": "the update's own frames, commands 60..6F", "port": "USB", "does": "the companion: patterns, sounds, the song and the settings as files",
             "source": at("base/device/companion.c", r"0x60  the capability query")}],
        "not_midi": {"usb_audio": {"channels": 10, "1-2": "the mix", "3-10": "S1..S4, D1..D4", "source": at("terykons/fm1.toml", r"^usb_audio_channels = 10")}}}


# ------------------------------------------------------------------ --host: tried in a simulator, as a hand does ---
TRY = [  # what to press first, the knob, the parameter (params.json), what the simulator's voice calls it
    ("tap ENV", "K1", "env-attack", "ATTACK"), ("tap ENV\ntap ENV", "K2", "env-2-curve", "CURVE"),
    ("tap LFO", "K3", "mod-lfo-dest", "LFO DEST"), ("tap FX", "K2", "hall-time", "TIME"),
    ("tap FX\ntap FX", "K1", "tape-quality", "QUALITY"), ("tap FX\ntap FX\ntap FX", "K2", "echo-time", "TIME"),
    ("tap FX\n" * 5, "K3", "glue-release", "RELEASE"), ("tap FX\n" * 6, "K1", "eq-low", "LOW"),
    ("tap SEL\ntap SEL", "K1", "pan-pan", "PAN S1"), ("tap SEL\n" * 4, "K3", "sidechain-thresh", "THRESH"),
    ("tap HOME", "K1", "tempo-tempo", "TEMPO"), ("tap ARP", "K2", "arp-rate", "RATE"), ("tap GLO", "K3", "glo-metronome", "METRONOME"),
    ("tap GLO\n" * 7, "K3", "screen-show", "SHOW"), ("tap EDIT", "K1", "synth-waveshape-osc-fold", "FOLD"),
    ("tap EDIT\n" * 3, "K1", "filter-cutoff", "CUTOFF"), ("tap EDIT\n" * 5, "K2", "character-type", "TYPE"),
    ("tap EDIT\n" * 6, "K3", "sub-octave", "OCTAVE"), ("tap EDIT\n" * 8, "K1", "synth-output-tune", "TUNE"),
    ("turn SELECT 4\n" + "tap EDIT\n" * 3, "K2", "drum-click-color", "COLOR"),
    ("turn ALGO 17\nwait 2500\ntap EDIT\ntap EDIT", "K1", "synth-6op-routing-algorithm", "ALGORITHM"),
]


def try_host(host, pars, work):
    by = {p["id"]: p for p in pars["params"]}
    bad = 0
    print(f"tried in {host}:")
    for press, knob, pid, called in TRY:
        p = by.get(pid)
        if not p:
            die(f"--host: no parameter {pid}")
        o = p.get("options")
        ends = (o[0], o[-1]) if o else (p["range"]["from"], p["range"]["to"])
        n = p.get("detents") or (len(o) if o else p["range"]["values"])

        def run(turns):
            f = work / "try.txt"
            f.write_text("wait 4000\n" + press.strip() + "\nwait 100\nlisten\n" + turns + "wait 700\n")
            r = subprocess.run([host, str(f), str(work / "shots")], capture_output=True, text=True, cwd=work)
            return [m[1] for m in re.finditer(rf"^said!?: {re.escape(called)} (.*)$", r.stdout, re.M)]
        low, high = run(f"turn {knob} {-n - 5} 10\n"), run(f"turn {knob} {n + 5} 10\n")
        # the default: a detent up from it and down again says it (at the top: down and up)
        back = run(f"turn {knob} 1 400\nturn {knob} -1 400\n") + ["|"] + run(f"turn {knob} -1 400\nturn {knob} 1 400\n")

        def is_(s, v):
            s, v = s.replace("+", "").rstrip("%"), v.replace("+", "").rstrip("%")
            return s == v or s.startswith(v + " ")
        d = p["default"]
        ok = [bool(low) and is_(low[-1], ends[0]), bool(high) and is_(high[-1], ends[1]), d.startswith("the ") or any(is_(s, d) for s in back)]
        bad += not all(ok)
        print(f"  {'ok ' if all(ok) else 'BAD'} {pid:28} {low[-1] if low else '?':>10} .. {high[-1] if high else '?':<12} default {d}"
              + ("" if all(ok) else f"   written {ends}, heard {back}"))
    print(f"  {len(TRY) - bad} of {len(TRY)} as written")
    return bad


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--host", metavar="PATH", help="an already built simulator to try a dozen knobs in")
    a.add_argument("--check", action="store_true", help="write nothing, fail on a difference")
    a.add_argument("--work", metavar="DIR", help="keep the copy here")
    a.add_argument("--out", metavar="DIR", default=str(ROOT / "docs" / "data"))
    a = a.parse_args()
    tmp = None if a.work else tempfile.mkdtemp(prefix="terykons-data-")
    work = pathlib.Path(a.work or tmp).resolve()
    work.mkdir(parents=True, exist_ok=True)
    try:
        rec = build(work)
        files = {"engines": engines(rec), "presets": presets(rec), "params": params(rec)}
        files["midi"] = midi(rec, files["params"])
        files["fm_algorithms"] = fm_algorithms(rec, fm_table(work))
        out = pathlib.Path(a.out)
        differ = []
        for name, data in files.items():
            t = dumps({"made_by": "docs/tools/dump_data.py", **data}) + "\n"
            json.loads(t)
            f = out / f"{name}.json"
            if a.check:
                if not f.exists() or f.read_text(encoding="utf-8") != t:
                    differ.append(f.name)
            else:
                out.mkdir(parents=True, exist_ok=True)
                f.write_text(t, encoding="utf-8")
        for name in ("engines", "params", "presets"):
            print(name + ": " + ", ".join(f"{k} {v}" for k, v in files[name]["counts"].items() if not isinstance(v, dict)))
        if differ:
            die("not what the firmware says: " + ", ".join(differ) + " (run dump_data.py)")
        if a.host and try_host(str(pathlib.Path(a.host).resolve()), files["params"], work):
            die("the simulator and the data differ")
    finally:
        if tmp:
            shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
