#!/usr/bin/env python3
"""(1.6.1) every test that needs no FM-1, side by side: the simulator's scripts (*.txt; what each checks is in its first
lines), the C and C++ tests and the companion's. About half a minute.
    python3 base/tools/build.py terykons --host   (the simulator first)
    python3 terykons/tests/run_all.py [NAME ...]  (NAME: some of the scripts only)
A script's log and pictures stay in terykons/build/tests/NAME/. screens.txt and icon_sheet.txt only make the documents'
pictures and are not run here."""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = ROOT / "terykons" / "tests"
HOST = ROOT / "terykons" / "build" / "host" / "terykons_host"
OUT = ROOT / "terykons" / "build" / "tests"
PICTURES = {"screens", "icon_sheet"}
TOOLS = ["run_seq_test.py", "run_presets_test.py", "run_bus_test.py", "run_cuts_test.py", "run_voice_test.py", "run_ble_test.py", "run_migrate_test.py",
         "run_dual_core_test.py", "three_pack_test.py", "companion_test.py", "site_analytics_test.py", "live_audio.py", "gain_audio.py", "factory_test.py", "packs_test.py", "cache_ram_test.py",
         "music_flash_test.py", "package_test.py", "font_only_test.py"]


def run(name):
    out = OUT / Path(name).stem
    out.mkdir(parents=True, exist_ok=True)
    cmd = [sys.executable, str(HERE / name)] if name.endswith(".py") else [str(HOST), str(HERE / f"{name}.txt"), str(out)]
    cwd = HERE.parent if name == "live_audio.py" else ROOT   # (it looks for the simulator from there)
    r = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, errors="replace")
    (out / "log").write_text(r.stdout)
    if not r.returncode:
        return name, []
    bad = [l for l in r.stdout.splitlines() if "FAIL" in l or "rror" in l]
    return name, (bad or r.stdout.splitlines()[-3:] or ["no output"])[:5] + [f"exit {r.returncode}: {out / 'log'}"]


def main():
    if not HOST.exists():
        sys.exit("the simulator is missing: python3 base/tools/build.py terykons --host")
    scripts = sys.argv[1:] or sorted(p.stem for p in HERE.glob("*.txt") if p.stem not in PICTURES)
    jobs = scripts + ([] if sys.argv[1:] else TOOLS)
    with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        failed = [r for r in pool.map(run, jobs) if r[1]]
    for name, lines in failed:
        print(f"{name}:", *lines, sep="\n    ")
    print(f"{len(jobs) - len(failed)} of {len(jobs)} pass")
    sys.exit(bool(failed))


if __name__ == "__main__":
    main()
