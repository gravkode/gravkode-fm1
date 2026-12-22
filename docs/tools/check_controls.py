#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""docs/data/controls.json checked against the simulator: does the instrument still do what the control map says?

    python3 docs/tools/check_controls.py --host terykons/build/host/terykons_host
    python3 docs/tools/check_controls.py --host HOST --only undo,page:hall,engine:SPEECH -v

Four kinds of check, each a simulator of its own, side by side (a few seconds in all):
  an entry   its script: `pre` (before power-on), `setup`, then `do`. The screen reader must say the words of `says`, in this
             order, none of `never_says`, and every line of `expect` must hold.
  page:ID    the page opened by its `setup` says its place (PAGE MIXER, 1 OF 5), and each of its four knobs, turned, says its
             name, or nothing where the map says there is none.
  locks:ID   which of the page's four knobs lock with a step held, and which say LOCK NOT ON THIS PAGE.
  engine:N   an engine's sound pages: EDIT from the first to the last, their names, how many, and each knob's name.
It ends with 1 if anything differs. A difference after a change of the firmware is a change of the control map: correct the
JSON (and the manual), or the firmware."""
import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SETTLE = "wait 60"                           # after each command: a frame or two, as a hand would
COMMON = ["FILTER", "FLT MOD", "CHARACTER", "SUB", "UNISON", "OUTPUT"]


def settled(commands, ms=SETTLE):
    out = []
    for c in commands:
        out.append(c)
        if not c.startswith(("wait", "echo", "expect")):
            out.append(ms)
    return out


class Sim:
    def __init__(self, host):
        self.host = str(Path(host).resolve())

    def run(self, commands, pre=()):
        """-> the simulator's lines"""
        with tempfile.TemporaryDirectory(prefix="controls_") as d:
            script = Path(d, "script.txt")
            script.write_text("\n".join([*pre, "wait 600", "listen", *commands]) + "\n", encoding="utf-8")
            r = subprocess.run([self.host, str(script), d], cwd=d, capture_output=True, text=True, errors="replace", timeout=60)
        return (r.stdout + r.stderr).splitlines()


def spoken(lines):
    return [m[1] for m in (re.match(r"said!?: (.*)", x) for x in lines) if m]


def parts(lines):
    """the words said after each `echo @@NAME`"""
    out, at = {}, None
    for x in lines:
        if x.startswith("@@"):
            at = out.setdefault(x[2:], [])
        elif at is not None:
            at += spoken([x])
    return out


def failures(lines):
    return [x.strip() for x in lines if x.strip().startswith("FAIL") or "unknown" in x]


def check_entry(sim, e):
    s = e["script"]
    lines = sim.run([*settled(s["setup"]), SETTLE, "echo @@DO", "wait 1", *settled(s["do"]), SETTLE,
                     *("expect " + x for x in s["expect"])], s.get("pre", ()))
    said = parts(lines).get("DO")
    if said is None:
        return ["the script did not run: " + " / ".join(lines[-2:])]
    bad, i = failures(lines), 0
    for w in s["says"]:
        j = next((j for j in range(i, len(said)) if w in said[j]), None)
        if j is None:
            bad.append(f"not said: {w!r}; said: {said[-6:]}")
            break
        i = j + 1
    return bad + [f"said {x!r}" for x in said if any(w in x for w in s.get("never_says", ()))]


def knob_turns(name, turns):
    return [x for k in range(1, 5) for x in (f"echo @@{name}{k}", *settled([f"turn K{k} {t}" for t in turns], "wait 90"))]


def named(got, want, name):
    """a knob's words against its name on the page"""
    if want is None:
        return [f"{name}: said {got[:2]}, nothing expected"] if got else []
    return [] if any(x.startswith(want) for x in got) else [f"{name}: {want!r} expected, said {got[:2]}"]


def check_page(sim, p):
    s = p["script"]
    lines = sim.run(["echo @@OPEN", *settled(s["setup"]), *knob_turns("K", s["turns"])])
    said, bad = parts(lines), failures(lines)
    if s["page"] and s["page"] not in said.get("OPEN", ()):
        bad.append(f"{s['page']!r} expected, said {said.get('OPEN', [])[-1:]}")
    for k in range(4):
        bad += named(said.get(f"K{k + 1}", []), s["says"][k], f"K{k + 1}")
    return bad


def check_locks(sim, p):
    locks = p.get("locks") or [bool(k and k.get("locks")) for k in p["knobs"]]
    said, bad = parts(sim.run([*settled(p["lock_setup"]), *knob_turns("K", (1, -1, -1))])), []
    for k, want in enumerate(locks):
        got = said.get(f"K{k + 1}", [])
        if want != any(x.startswith("LOCK ") and x != "LOCK NOT ON THIS PAGE" for x in got):
            bad.append(f"K{k + 1} {'locks' if want else 'does not lock'} by the map, said {got[:2]}")
    return bad


def check_engine(sim, e, common, deep=False):
    drum = e["track"] == "drum"
    head = ["turn SELECT 4", "wait 1700"] if drum else []
    if e["turns_of_algorithm"]:
        head += [f"turn ALGO {e['turns_of_algorithm']}", "wait 1700"]
    if deep:
        head += settled(["tap EDIT", "press EDIT", "turn K4 1", "release EDIT", "tap HOME"])
    want = e["deep_pages" if deep else "pages"] + ([] if drum else common)
    c = list(head)
    for n in range(len(want)):
        c += [f"echo @@P{n}", "tap EDIT", SETTLE, *knob_turns(f"P{n}K", (1, -1, -1, 1))]
    lines = sim.run(c)
    said, bad = parts(lines), failures(lines)
    if e["deep_pages_in_all" if deep else "pages_in_all"] != len(want):
        bad.append("the pages' number in the JSON does not add up")
    for n, p in enumerate(want):
        title = f"PAGE {p['name']}, {n + 1} OF {len(want)}"      # (OP n: the operator chosen, 1 to 6)
        if not any(re.sub(r"^PAGE OP \d", "PAGE OP n", x) == title for x in said[f"P{n}"]):
            bad.append(f"{title!r} expected, said {said[f'P{n}'][:1]}")
        for k, name in enumerate(p["knobs"]):
            name = {"VOICES": "S1 VOICES", "OP": "PAGE OP"}.get(name, name)
            bad += named(said[f"P{n}K{k + 1}"], name, f"{p['name']} K{k + 1}")
    return bad


def main():
    a = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    a.add_argument("--host", required=True, help="the simulator (terykons/build/host/terykons_host)")
    a.add_argument("--json", default=Path(__file__).resolve().parents[1] / "data" / "controls.json", type=Path)
    a.add_argument("--only", default="", help="names or their beginnings, by commas: lock,page:,engine:SPEECH")
    a.add_argument("--jobs", type=int, default=min(8, os.cpu_count() or 4))
    a.add_argument("-v", "--verbose", action="store_true", help="every check, not only what differs")
    o = a.parse_args()
    if not Path(o.host).is_file():
        sys.exit(f"no simulator at {o.host}")
    data, sim = json.loads(o.json.read_text(encoding="utf-8")), Sim(o.host)
    entries = [e for c in data["controls"] for e in c["entries"]]
    common = [{"name": p["name"], "knobs": [k and k["name"] for k in p["knobs"]]} for p in data["pages"]
              if p["name"] in COMMON and p["id"].startswith("sound.")]
    jobs = [(e["id"], check_entry, (e,)) for e in entries if "script" in e]
    jobs += [("page:" + p["id"], check_page, (p,)) for p in data["pages"] if "script" in p]
    jobs += [("locks:" + p["id"], check_locks, (p,)) for p in data["pages"] if "lock_setup" in p]
    jobs += [("engine:" + e["name"] + (" drum" if e["track"] == "drum" else ""), check_engine, (e, common)) for e in data["engines"]]
    jobs += [("engine:" + e["name"] + " deep", check_engine, (e, common, True)) for e in data["engines"] if "deep_pages" in e]
    only = tuple(x for x in o.only.split(",") if x)
    if only:
        jobs = [j for j in jobs if j[0].startswith(only)]
    bad = {}
    with ThreadPoolExecutor(o.jobs) as x:
        for (name, _, _), r in zip(jobs, x.map(lambda j: j[1](sim, *j[2]), jobs)):
            if r:
                bad[name] = r
                print(f"DIFFERS {name}\n" + "\n".join("    " + x for x in r))
            elif o.verbose:
                print("ok      " + name)
    ran = {j[0] for j in jobs}
    short = [s["entry"] for s in data["shortcuts"] if s["entry"] in ran]
    print(f"{len(jobs) - len(bad)} of {len(jobs)} checks hold; {sum(s not in bad for s in short)} of the {len(short)} shortcuts "
          f"among them, {sum('script' not in e for e in entries)} entries have no script")
    if not jobs:
        sys.exit("nothing to check")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
