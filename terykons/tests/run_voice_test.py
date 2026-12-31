#!/usr/bin/env python3
"""Which voice a new note takes, and UNISON's stacks (voice_choice.c), without the platform or the DSP."""
import os
from pathlib import Path
import subprocess

app = Path(__file__).resolve().parents[1]
out = app / "build" / "host"
out.mkdir(parents=True, exist_ok=True)
exe = out / "voice_choice"
subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-O2", "-Wall", "-Wextra", "-DPLAT_HOST", "-I" + str(app),
                "-I" + str(app.parent / "base" / "include"), str(app / "tests/voice_choice.c"), str(app / "synth/synth.c"),
                str(app / "synth/envelope.c"), "-o", str(exe), "-lm"], check=True)
subprocess.run([str(exe)], check=True)
