#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Kostiantyn Odynets
"""Write presets/three_packed.h, the factory banks as the firmware keeps them (presets/three_pack.h), from
presets/three.h: python3 terykons/tools/pack_three.py after every change to three.h, then pack_beside.py write
(1.10: the packed banks lie beside the image, with their CRC in app/beside_packed.h).

The packing is done by a small C program compiled with the computer's compiler (CC, or cc) against the app's own
headers, so three.h is read as the firmware reads it. The program unpacks every sound again with three_pack.h's
three_unpack and stops unless all its bytes are the same as three.h's (0.75: its CHARACTER, SUB, UNISON and filter
model kept; a sound that leaves them out, a drum's, none: 0; chr[]'s reserved rest must be 0).
--check: write nothing; exit 1 unless the file is what three.h gives now (tests/three_pack_test.py)."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
OUT = APP / "presets" / "three_packed.h"
PROG = r'''
#include <stdio.h>
#include "three_pack.h"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"   /* (three.h's drums without CHARACTER, SUB) */
#include "three.h"
#define BANKS (sizeof three / sizeof three[0])
#define SOUNDS (sizeof three[0] / sizeof three[0][0])
static uint8_t blob[sizeof three];
int main(void)
{
    uint32_t at[BANKS][SOUNDS], n = 0;
    for (uint32_t b = 0; b < BANKS; b++)
        for (uint32_t i = 0; i < SOUNDS; i++) {
            const uint8_t *s = (const uint8_t *)&three[b][i];
            uint32_t used = GRAV_CONTROL_BYTES;
            while (used && s[THREE_VALUES + used - 1u] == 0xFFu)
                used--;
            at[b][i] = n;
            memcpy(blob + n, s, THREE_VALUES);
            n += THREE_VALUES;
            blob[n++] = (uint8_t)used;
            memcpy(blob + n, s + THREE_VALUES, used);
            n += used;
            memcpy(blob + n, s + THREE_VALUES + GRAV_CONTROL_BYTES, THREE_TAIL);
            n += THREE_TAIL;
            preset_t back;
            three_unpack(blob + at[b][i], &back);
            if (memcmp(&back, &three[b][i], sizeof back) || three_size(blob + at[b][i]) != n - at[b][i]) {
                fprintf(stderr, "pack_three: bank %u sound %u does not come back the same\n", b, i);
                return 1;
            }
        }
    if (n > 0xFFFFu) {
        fprintf(stderr, "pack_three: %u bytes: THREE_AT's offsets are 16-bit\n", n);
        return 1;
    }
    printf("/* Written by tools/pack_three.py from three.h (%u bytes, %u as preset_t): do not edit. Edit three.h, then\n"
           " * run python3 terykons/tools/pack_three.py. The format: three_pack.h */\n", n, (uint32_t)sizeof three);
    printf("static const uint8_t THREE_BLOB[%u] = {", n);
    for (uint32_t k = 0; k < n; k++)
        printf("%s%u%s", k % 32u ? "" : "\n    ", blob[k], k + 1u < n ? "," : "\n};\n");
    printf("static const uint16_t THREE_AT[%u][%u] = {\n", (uint32_t)BANKS, (uint32_t)SOUNDS);
    for (uint32_t b = 0; b < BANKS; b++) {
        printf("    {");
        for (uint32_t i = 0; i < SOUNDS; i++)
            printf("%u%s", at[b][i], i + 1u < SOUNDS ? "," : "");
        printf("}%s\n", b + 1u < BANKS ? "," : "");
    }
    printf("};\n");
    return 0;
}
'''


def packed():
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp) / "pack.c", Path(tmp) / "pack"
        src.write_text(PROG)
        subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-Wall", "-Wextra", "-Werror",
                        "-I" + str(APP / "presets"), "-I" + str(APP), str(src), "-o", str(exe)], check=True)
        return subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout


def main():
    text = packed()
    if "--check" in sys.argv[1:]:
        if not OUT.exists() or OUT.read_text() != text:
            print(f"{OUT.relative_to(APP.parent)} is not three.h's: run python3 terykons/tools/pack_three.py")
            return 1
        print("three_packed.h: three.h's")
        return 0
    OUT.write_text(text)
    print(f"{OUT.relative_to(APP.parent)}: {text.splitlines()[0][len('/* Written by tools/pack_three.py from three.h ('):].split(')')[0]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
