#!/usr/bin/env python3
"""(1.4) The master bus, GLUE and EQ, without the platform."""
import os
from pathlib import Path
import subprocess

app = Path(__file__).resolve().parents[1]
out = app / "build" / "host"
out.mkdir(parents=True, exist_ok=True)
exe = out / "bus_test"
subprocess.run([os.environ.get("CC", "cc"), "-std=gnu11", "-O2", "-DPLAT_HOST", "-Wall", "-Wextra", "-I" + str(app),
                "-I" + str(app.parent / "base" / "include"), str(app / "tests/bus_test.c"), "-o", str(exe), "-lm"], check=True)
subprocess.run([str(exe)], check=True)
