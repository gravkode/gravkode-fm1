#!/usr/bin/env python3
"""(1.16) The faces cut down to a few characters (fm1.toml font_only) have every one drawn in them. From 1.13 to 1.15 the
platform's calibration wrote the buttons' names in FONT_L, which by then had the letters of TERYKONS and little more: HOME
came out as "O E", FX as nothing.
    python3 terykons/tests/font_only_test.py"""
import re
import sys
import tomllib
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
only = dict(e.split(":", 1) for e in tomllib.loads((APP / "fm1.toml").read_text()).get("font_only", []))
source = {p: p.read_text() for d in ("app", "ui") for p in sorted((APP / d).glob("*.[ch]"))}
whole = "\n".join(source.values())


def names(array):
    body = re.search(rf"\b{array}\[[^=;]*=\s*\{{(.*?)\}};", whole, re.S)
    return re.findall(r'"([^"]*)"', body.group(1)) if body else sys.exit(f"FAIL: no array {array}")


# what each place that names FONT_L draws in it; a new place has to say so here
DRAWS = {"splash.c": ["TERYKONS"], "live_view.c": names("perf_fx_names"), "overlays.c": names("TRACK_NAME")}
bad = []
used = {p.name for p, t in source.items() if "&FONT_L" in t}
if used != set(DRAWS):
    bad.append(f"FONT_L is drawn in {sorted(used)}, this test knows {sorted(DRAWS)}")
need = {c for l in DRAWS.values() for s in l for c in s if c != " "}
if "L" in only and need != set(only["L"]):
    bad.append(f"fm1.toml's L: lacks {sorted(need - set(only['L']))}, has {sorted(set(only['L']) - need)} for nothing")
if set(only) - {"L"}:
    bad.append(f"font_only cuts {sorted(only)}: only L is looked at here")
big = re.search(r"#define APP_BIG_FONT FONT_(\w+)", (APP / "app.h").read_text())
if not big or big.group(1) in only:
    bad.append("app.h: APP_BIG_FONT (the calibration's names) has to be a whole face")
print("\n".join("FAIL: " + b for b in bad) or f"ok: {len(need)} characters in FONT_L, each drawn")
sys.exit(bool(bad))
