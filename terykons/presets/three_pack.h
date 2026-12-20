/* (0.70) The factory banks (three.h: Club, W and I, 32 sounds each) as the firmware keeps them: three_packed.h, which
 * tools/pack_three.py writes from three.h. A sound is its bytes as preset_t lays them out, but of its 156 control
 * values only those up to the last one set (the rest are GRAV_AUTO, 255: most engines use a few), their count
 * before them, and of chr[] only the fields used: 7 KB in the flash instead of 20. three_unpack makes the preset_t back, byte for byte (the script
 * checks every sound so before it writes the file; tests/three_pack_test.py that the file is three.h's).
 * three.h stays the one to edit: then run python3 terykons/tools/pack_three.py */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "presets.h"

#define THREE_VALUES offsetof(preset_t, controls.value)                     /* the bytes before the values */
#define THREE_END (offsetof(preset_t, chr) + PRESET_CHR_USED)   /* (0.75) a factory sound's bytes: up to its
                                          * CHARACTER, SUB, UNISON and filter model (0.71..0.74: up to chr_set, those
                                          * none); chr[]'s reserved rest 0 */
#define THREE_TAIL (THREE_END - THREE_VALUES - GRAV_CONTROL_BYTES)        /* those after the values */

static inline uint32_t three_size(const uint8_t *s)    /* a packed sound's bytes */
{
    return (uint32_t)(THREE_VALUES + 1u + s[THREE_VALUES] + THREE_TAIL);
}

static inline void three_unpack(const uint8_t *s, preset_t *p)
{
    uint8_t *d = (uint8_t *)p;
    const uint32_t n = s[THREE_VALUES];
    memcpy(d, s, THREE_VALUES);
    memcpy(d + THREE_VALUES, s + THREE_VALUES + 1u, n);
    memset(d + THREE_VALUES + n, 0xFF, GRAV_CONTROL_BYTES - n);   /* GRAV_AUTO */
    memcpy(d + THREE_VALUES + GRAV_CONTROL_BYTES, s + THREE_VALUES + 1u + n, THREE_TAIL);
    memset(d + THREE_END, 0, sizeof *p - THREE_END);   /* (0.71; 0.75: chr[]'s reserved) */
}
