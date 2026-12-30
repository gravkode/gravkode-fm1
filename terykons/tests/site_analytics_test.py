#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The site's Google Analytics block (0.70): the same in the front page (site/index.html) and the installer's hook
(web/install_app.js, fm1.toml install_app), its GA_ID empty or a measurement ID (G-...), loaded only with a yes.
  python3 terykons/tests/site_analytics_test.py"""
import re
import sys
from pathlib import Path

APP = Path(__file__).resolve().parents[1]


def block(path):
    text = (APP / path).read_text(encoding="utf-8")
    found = re.findall(r"/\* analytics:.*?/\* :analytics \*/", text, re.S)
    if len(found) != 1:
        sys.exit(f"FAIL {path}: {len(found)} analytics blocks, not one")
    return [line.strip() for line in found[0].splitlines()]   # (the hook's is indented)


def main():
    front, hook = block("site/index.html"), block("web/install_app.js")
    if front != hook:
        diff = next(i for i, (a, b) in enumerate(zip(front + [""], hook + [""])) if a != b)
        sys.exit(f"FAIL the two analytics blocks differ at their line {diff + 1}:\n  {front[diff:diff + 1]}\n  {hook[diff:diff + 1]}")
    ids = re.findall(r"GA_ID = '([^']*)'", "\n".join(front))
    if len(ids) != 1 or not re.fullmatch(r"(G-[A-Z0-9]{4,16})?", ids[0]):
        sys.exit(f"FAIL GA_ID {ids}: empty or G-XXXXXXX")
    joined = "\n".join(front)
    if joined.count("googletagmanager.com") != 1 or "function load()" not in joined or "c === 'yes'" not in joined:
        sys.exit("FAIL GA's script must load in load() alone, on a yes")
    if joined.count("location.hostname !== 'gravkode.github.io') return;") != 1:
        sys.exit("FAIL GA must load on gravkode.github.io alone: a build looked at on a computer is no visitor")
    if 'install_app = "web/install_app.js"' not in (APP / "fm1.toml").read_text(encoding="utf-8"):
        sys.exit("FAIL fm1.toml has no install_app: the installer counts nothing")
    if "firmware_install" not in (APP / "web/install_app.js").read_text(encoding="utf-8"):
        sys.exit("FAIL the installer's hook sends no firmware_install")
    print(f"site_analytics_test: ok (GA_ID {ids[0] or 'empty: off'})")


main()
