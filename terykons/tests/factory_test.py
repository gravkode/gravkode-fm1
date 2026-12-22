# SPDX-License-Identifier: MPL-2.0
"""(1.7) the factory music in the image (app/factory_packed.h) is what terykons/music's pieces give"""
import subprocess
import sys
from pathlib import Path

sys.exit(subprocess.call([sys.executable, str(Path(__file__).resolve().parents[1] / "music" / "pack.py"), "check"]))
