#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Kostiantyn Odynets
"""What lies in the flash beside the image, as the factory music does (music/pack.py): the image has no room for it, and
the package carries it (fm1.toml extras) for the update loader to write. Two regions, each checked by its CRC at power-on
(app/beside.c):
    fm      0x93000   the 6-OP FM engines' three banks of 32 patches (vendor/plaits/resources.cc syx_bank_0..2)
    sounds  0xF7000   the factory banks as packed (presets/three_packed.h), then HOME's pictures (ui/scene_sprites.h)
and after them, wherever they fit, SPEECH's banks of words (vendor/plaits, lpc_speech_synth_words.cc bank_0..5; WORDS).
The simulator and the browser have them compiled in.
    python3 terykons/tools/pack_beside.py write           app/beside_packed.h: where, how long, their CRC-32
    python3 terykons/tools/pack_beside.py check           that file is what the sources give now
    python3 terykons/tools/pack_beside.py region fm FILE  the sectors as the package has them"""
import re
import sys
import zlib
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
OUT = APP / "app" / "beside_packed.h"
SECTOR = 0x1000
PLACES = {"fm": (0x93000, 0x97000), "sounds": (0xF7000, 0xFC000)}   # (plat.h PLAT_XDATA0, the end of PLAT_XDATA1)
WORDS = {"fm": (2, 3), "sounds": (4, 0, 1, 5)}   # (1.16) which banks of words each region ends with: 20 and 11 bytes left over


def array(path, name):
    m = re.search(rf"\b{name}\[(\w*)\]\s*=\s*\{{([^}}]*)\}}", (APP / path).read_text())
    if not m:
        raise SystemExit(f"pack_beside: no {name} in {path}")
    data = bytes(int(x, 0) for x in re.findall(r"0[xX][0-9A-Fa-f]+|\d+", re.sub(r"/\*.*?\*/|//[^\n]*", "", m.group(2), flags=re.S)))
    if m.group(1).isdigit() and int(m.group(1)) != len(data):
        raise SystemExit(f"pack_beside: {name} has {len(data)} bytes, not {m.group(1)}")
    return data


def parts():
    fm = [array("vendor/plaits/resources.cc", f"syx_bank_{i}") for i in range(3)]
    if any(len(b) != 4096 for b in fm):
        raise SystemExit("pack_beside: a 6-OP bank is 32 patches of 128 bytes")
    three = array("presets/three_packed.h", "THREE_BLOB")
    art = array("ui/scene_sprites.h", "SCENE_ART")
    data, at = {"fm": b"".join(fm), "sounds": three + art}, {}
    for name, banks in WORDS.items():
        for i in banks:
            at[i] = len(data[name])
            data[name] += array("vendor/plaits/dsp/speech/lpc_speech_synth_words.cc", f"bank_{i}")
    return data, len(three), len(art), [at[i] for i in range(len(at))]


def region(data, pad):
    raw = b"\xff" * pad + data
    return raw + b"\xff" * (-len(raw) % SECTOR)


def right(raw):
    """no sector reads as an update's record ("AT" 0xF06 bytes in), which the update loader would strike out"""
    return all(raw[s + 0xF06:s + 0xF08] != b"AT" for s in range(0, len(raw), SECTOR))


def placed(name, data):
    pad = next(k for k in range(256) if right(region(data, k)))
    lo, hi = PLACES[name]
    if len(region(data, pad)) > hi - lo:
        raise SystemExit(f"pack_beside: {name}: {len(data)} bytes, {hi - lo} is the room")
    if f'"{{gen}}/beside_{name}.bin@0x{lo:X}"' not in (APP / "fm1.toml").read_text():
        raise SystemExit(f"pack_beside: fm1.toml's extras do not put beside_{name}.bin at 0x{lo:X}")
    return pad


def text():
    data, three, art, words = parts()
    out = ["/* Written by tools/pack_beside.py: do not edit. What lies in the flash beside the image (app/beside.c) */"]
    for name, d in data.items():
        n = name.upper()
        out += [f"#define BESIDE_{n}_LO 0x{PLACES[name][0]:X}u", f"#define BESIDE_{n}_PAD {placed(name, d)}u",
                f"#define BESIDE_{n}_LEN {len(d)}u", f"#define BESIDE_{n}_CRC 0x{zlib.crc32(d):08X}u"]
    out += [f"#define BESIDE_ART_AT {three}u              /* in the sounds' region: HOME's pictures, after the factory banks */",
            f"#define BESIDE_ART_LEN {art}u",
            f"#define BESIDE_WORDS_AT {{{', '.join(f'{w}u' for w in words)}}}   /* SPEECH's banks of words, each in its region: */",
            f"#define BESIDE_WORDS_FM 0x{sum(1 << i for i in WORDS['fm']):02X}u             /* these (a bit each) in the FM banks', the rest in the sounds' */"]
    return "\n".join(out) + "\n"


def main():
    a = sys.argv[1:]
    if a[:1] == ["write"]:
        OUT.write_text(text())
        print(OUT.read_text(), end="")
    elif a[:1] == ["check"]:
        if OUT.read_text() != text():
            raise SystemExit(f"{OUT.name} is not what the sources give: python3 terykons/tools/pack_beside.py write")
        print(f"{OUT.name}: " + ", ".join(f"{n} {len(d)} bytes" for n, d in parts()[0].items()))
    elif a[:1] == ["region"] and len(a) == 3 and a[1] in PLACES:
        if OUT.read_text() != text():
            raise SystemExit(f"{OUT.name} is not what the sources give: python3 terykons/tools/pack_beside.py write")
        d = parts()[0][a[1]]
        Path(a[2]).write_bytes(region(d, placed(a[1], d)))
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
