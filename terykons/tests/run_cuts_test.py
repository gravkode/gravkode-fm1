#!/usr/bin/env python3
"""LIVE's effects (dsp/cuts.inc) over a random hand, with the compiler's address and undefined-behaviour checks."""
import pathlib
import subprocess
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    exe = pathlib.Path(tmp) / "cuts"
    subprocess.run(["cc", "-std=gnu11", "-O1", "-g", "-Wall", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                    str(HERE / "cuts_test.c"), "-o", str(exe), "-lm"], check=True)
    raise SystemExit(subprocess.run([str(exe)]).returncode)
