#!/usr/bin/env python3
"""(1.8) The undo's memory is the cache's (fm1.toml cache_ram_ways, app/state.c undo_room). An FM-1 whose cache fails its
test at power-on (never seen) goes without: no UNDO, RANDOM or DEMOS, each said on the screen, and all the rest as ever.
The simulator plays one with FM1B_CACHE_RAM_FAIL=1; the same script then runs on a good one, where all three work.
    python3 terykons/tests/cache_ram_test.py [OUTDIR]"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HOST = ROOT / "terykons" / "build" / "host" / "terykons_host"

# a new FM-1: its demos in 1..6, or none; a step on, the pattern cleared, HOME + SEQ; RANDOM; DEMOS
SCRIPT = """wait 600
demos_new 1
power
wait 9000
expect patterns_used {used}
press HOME
tapkey w9
wait 60
release HOME
wait 300
expect pattern 9
tap SEQ
wait 30
tapkey w0
wait 30
expect step0 1
listen
press SEQ
wait 30
press REC
wait 1500
release REC
release SEQ
wait 100
expect step0 0
press HOME
tap SEQ
release HOME
wait 100
said UNDO {undo}
expect step0 {back}
expect undo {of}
tapkey w1
wait 30
tap HOME
wait 30
tap ARP
wait 30
tap ARP
wait 30
tap ARP
wait 30
expect page 34
turn K1 50
wait 30
said {random}
expect random0 {amount}
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 30
tap GLO
wait 100
expect page 23
turn K1 1
wait 1500
said DEMOS {demos}
tap PLAY
wait 1000
expect seq_playing 1
"""
BAD = dict(used=0, undo="NOTHING", back=0, of=-1, random="RANDOM NO MEMORY", amount=0, demos="FAILED")
GOOD = dict(used=63, undo="PATTERN 10", back=1, of=9, random="NOTES 50%", amount=50, demos="IN 1 2 3 4 5 6")


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else tempfile.mkdtemp())
    out.mkdir(parents=True, exist_ok=True)
    failed = 0
    for name, want in (("bad", BAD), ("good", GOOD)):
        f = out / f"{name}.txt"
        f.write_text(SCRIPT.format(**want))
        env = dict(os.environ, FM1B_CACHE_RAM_FAIL="1" if name == "bad" else "0")
        r = subprocess.run([str(HOST), str(f), str(out)], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           errors="replace")
        bad = [x for x in r.stdout.splitlines() if "FAIL" in x or "rror" in x]
        print(f"{'FAIL' if r.returncode else 'ok'} the cache's memory {name}", *bad, sep="\n    ")
        failed += r.returncode != 0
    sys.exit(bool(failed))


if __name__ == "__main__":
    main()
