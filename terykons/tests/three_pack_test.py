#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Kostiantyn Odynets
"""presets/three_packed.h is what three.h gives now (tools/pack_three.py --check: it packs three.h again, unpacks
every sound and compares all its bytes, then compares the file)."""
import subprocess
import sys
from pathlib import Path

sys.exit(subprocess.run([sys.executable, str(Path(__file__).resolve().parents[1] / "tools" / "pack_three.py"),
                         "--check"]).returncode)
