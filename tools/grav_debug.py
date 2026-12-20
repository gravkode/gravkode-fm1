#!/usr/bin/env python3
"""Read Terykons' dual-core DEBUG counters over USB-MIDI, without changing settings."""
import json
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "base" / "tools"))   # (fm1-base's fm1_remote)
from fm1_remote import FM1

HEADER = [0x7D, 0x47, 0x44]
FIELDS = (
    "dual_requested", "cpu1_on", "cpu1_error", "synth0_us", "synth1_us", "fx_us", "wait_us",
    "avg_pct", "last_us", "peak_us", "budget_us", "overloads", "xruns", "voices", "mask0", "mask1",
    "jobs", "steals", "shed", "queue_overflows", "bad_jobs", "stack_bytes",
)


UI_HEADER = [0x7D, 0x47, 0x55]
UI_FIELDS = ("fps", "knob_ms", "knob_max_ms", "dial_frames", "grid_frames")


def snapshot(fm, ui=False):
    header, fields = (UI_HEADER, UI_FIELDS) if ui else (HEADER, FIELDS)
    for _ in fm.inp.iter_pending():
        pass
    fm.sysex(header)
    frames = fm.frames(header, 2.0, until=lambda _: True)
    if not frames:
        raise RuntimeError("No DEBUG reply: install the dual-core debug firmware first")
    data = frames[0]
    if len(data) != 1 + 5 * len(fields) or data[0] != 1:
        raise RuntimeError("Unsupported or incomplete DEBUG snapshot")
    values = [sum(data[1 + 5 * i + j] << (7 * j) for j in range(5)) for i in range(len(fields))]
    return dict(zip(fields, values))


if __name__ == "__main__":
    print(json.dumps(snapshot(FM1(), ui="--ui" in sys.argv), indent=2))
