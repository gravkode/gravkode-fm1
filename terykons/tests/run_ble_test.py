#!/usr/bin/env python3
"""What Bluetooth keeps in the flash (ble/rec.c), without the platform."""
import os
from pathlib import Path
import subprocess
import sys

app = Path(__file__).resolve().parents[1]
out = app / "build" / "host"
out.mkdir(parents=True, exist_ok=True)
exe = out / "ble_rec_test"
subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-DPLAT_HOST", "-I" + str(app),
                "-I" + str(app.parent / "base" / "include"), str(app / "tests" / "ble_rec_test.c"),
                str(app / "ble" / "rec.c"), str(app / "seq" / "bank.c"), str(app / "seq" / "seq.c"),
                "-o", str(exe)], check=True)
sys.exit(subprocess.run([str(exe)]).returncode)
