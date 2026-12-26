#!/usr/bin/env python3
"""(1.9.1) the package as another firmware takes it. The FM-1's running firmware checks a package before it hands over to the
update loader, and some take only one size: Skiff and FMini-1 refuse a flash.bin that is not 0x93000 bytes long, right after
the package's header ("the device stopped after 2 requests: nothing was written"). 1.6 to 1.9 were 0x97000 long.
    python3 terykons/tests/package_test.py             fm1.toml leaves the app slot at the ordinary size
    python3 terykons/tests/package_test.py FILE.fwsc   and that package is one they take"""
import importlib.util
import struct
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SLOT = 0x93000                          # flash.bin's length: the head and the ordinary app area
STAGE = 0x5000                          # the update loader's place in the flash while it waits (felucca-bsp ota.c OTA_AREA_LEN)
bad = 0


def ok(good, what):
    global bad
    bad += not good
    print(("ok   " if good else "FAIL ") + what)


def crc16(data, c=0):
    for x in data:
        c ^= x << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021 if c & 0x8000 else c << 1) & 0xFFFF
    return c


def enc(data):
    """JieLi's header cipher, key 0xFFFF"""
    k, out = 0xFFFF, bytearray()
    for x in data:
        out.append(x ^ (k & 0xFF))
        k = ((k << 1) ^ (0x1021 if k & 0x8000 else 0)) & 0xFFFF
    return bytes(out)


def u16(b, at):
    return struct.unpack_from("<H", b, at)[0]


def u32(b, at):
    return struct.unpack_from("<I", b, at)[0]


def package(path):
    spec = importlib.util.spec_from_file_location("fm1_install", ROOT / "base" / "tools" / "fm1_install.py")
    inst = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(ROOT / "base" / "tools"))
    spec.loader.exec_module(inst)
    image = inst.logical_image(Path(path).read_bytes())
    head, n = enc(image[:0x40]), 0
    n = u16(head, 8)
    ok(crc16(head[2:]) == u16(head, 0) and 0 < n <= 11 and crc16(image[0x40:0x40 + n * 0x50]) == u16(head, 2),
       f"the header and its list of {n} parts")
    parts = {}
    for i in range(n):
        e = enc(image[0x40 + i * 0x50:0x90 + i * 0x50])
        parts[u16(e, 0)] = (u32(e, 8), u32(e, 12))
    ok(0 in parts and 100 in parts, "flash.bin and ota.bin are in it")
    size = parts[0][1]
    ok(size == SLOT, f"flash.bin is {size:#x} long, {SLOT:#x} wanted")
    at, size = parts[100]
    ldr = image[at:at + size]
    body = u32(ldr, 8)
    ok(crc16(ldr[2:0x20]) == u16(ldr, 0) and u32(ldr, 4) == 0x20 and ldr[12] == 0x41 and size == body + 0x20
       and crc16(ldr[0x22:0x40]) == u16(ldr, 0x20) and u32(ldr, 0x28) == 0x01C0A800, "the update loader's heads")
    ok(crc16(ldr[0x20:]) == u16(ldr, 2), "the update loader's own sum")
    ok(body <= STAGE - 0x200, f"the update loader, {body} bytes, fits its place in the flash")
    mark = ldr.find(b"FELUCCA-LOADER-1", 0x48, 0x48 + 80)
    ok(mark >= 0 and u32(ldr, 0x24) <= 0x14000, "it is known as Felucca's, which writes the app area only")


conf = tomllib.loads((ROOT / "terykons" / "fm1.toml").read_text())
ok(conf.get("app_end", SLOT) == SLOT, "fm1.toml: the app slot ends where every firmware expects it")
for f in sys.argv[1:]:
    print(Path(f).name)
    package(f)
sys.exit(bool(bad))
