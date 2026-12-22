/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The factory music (1.7): five demos and a song, composed in terykons/music/ and kept packed (factory_packed.h, made by
 * its pack.py, which tells the packing). A demo is a pattern with everything of its own: sounds, mixer, MASTER, effect,
 * tempo. Unpacked into RAM one at a time, then saved as a pattern is (patterns.c). */
#include "factory_packed.h"
#define DEMOS (FACTORY_N - FACTORY_SONG_N)   /* the pieces 0 .. DEMOS - 1; then the song's patterns */
static const char *const DEMO_NAME[] = {
    "CLUB", "AMBIENT", "ELECTRO", "HARD TECHNO", "ACID TECHNO"
};
static const char *const DEMO_SHOWS[] = {
    "UPDRAFT", "FIRST LIGHT", "RELAY", "REDLINE", "BLACK GOLD"
};
_Static_assert(DEMOS == 5u && sizeof DEMO_NAME / sizeof DEMO_NAME[0] == DEMOS, "a name for each demo");
_Static_assert(FACTORY_N <= 16u, "demo_want's bits");

/* The five of 0.75 .. 1.6: the CRC-32 their slots hold (bank_head_t). A pattern with it, and nothing of its own, is one
 * of them as it came: GLO's DEMOS offers to put the new one in its place, never by itself */
static const uint32_t DEMO_OLD[DEMOS] = {0x1BCE5C06u, 0x03B9F3A6u, 0x1652BF7Au, 0x63FC92F4u, 0xBA764B9Fu};

#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static uint8_t demos_new = 0;            /* the simulator: a new FM-1 without them (its tests start empty);
                                          * "demos_new 1", then "power": as the FM-1 comes */
#else
#define demos_new 1
#endif

/* Byte i of a pattern as it is packed: its head; each track's head, then its steps a column at a time; the locks' number
 * and SPEED; the locks a column at a time, as many as there are; the sidechains; and what the pattern owns (own) */
_Static_assert(__builtin_offsetof(seq_pattern_t, track) == 8u && sizeof(seq_track_t) == 4u + 64u * 8u &&
               __builtin_offsetof(seq_pattern_t, lock) == 8u + 8u * 516u + 8u && sizeof(seq_step_t) == 8u, "pack.py's places");
static uint8_t *factory_byte(uint8_t *pat, uint8_t *own, uint32_t i)
{
    if (i < 8u)
        return pat + i;
    i -= 8u;
    if (i < 8u * 516u) {
        const uint32_t t = i / 516u, r = i % 516u;
        return pat + 8u + t * 516u + (r < 4u ? r : 4u + ((r - 4u) & 63u) * 8u + ((r - 4u) >> 6));
    }
    i -= 8u * 516u;
    if (i < 8u)
        return pat + 8u + 8u * 516u + i;
    i -= 8u;
    const uint32_t n = ((const seq_pattern_t *)(const void *)pat)->nlocks;
    if (i < 4u * n)
        return pat + __builtin_offsetof(seq_pattern_t, lock) + (i % n) * 4u + i / n;
    i -= 4u * n;
    return i < sizeof((seq_pattern_t *)0)->sc ? pat + __builtin_offsetof(seq_pattern_t, sc) + i
                                              : own + (i - sizeof((seq_pattern_t *)0)->sc);
}

typedef struct { const uint8_t *z; uint32_t at; } factory_bits_t;
static uint32_t factory_bit(factory_bits_t *b)
{
    const uint32_t at = b->at++;
    return b->z[at >> 3] >> (7u - (at & 7u)) & 1u;
}
static uint32_t factory_bits(factory_bits_t *b, uint32_t n)
{
    uint32_t v = 0;
    while (n--)
        v = v << 1 | factory_bit(b);
    return v;
}
static uint32_t factory_number(factory_bits_t *b)   /* one from 1 up: as many zeros as it has bits after its first */
{
    uint32_t n = 0;
    while (n < 16u && !factory_bit(b))
        n++;
    return 1u << n | factory_bits(b, n);
}

/* piece d into p and own (own_n bytes), told from the one it goes after (after, after_own: in the flash; 0: none). 1; 0:
 * its bytes are not what they must be (that one was changed) */
static int factory_unpack(uint32_t d, seq_pattern_t *p, uint8_t *own, uint32_t own_n, const seq_pattern_t *after,
                          const uint8_t *after_own)
{
    uint8_t *const pat = (uint8_t *)p, *const ref = (uint8_t *)(uintptr_t)after, *const ref_own = (uint8_t *)(uintptr_t)after_own;
    const uint32_t fixed = __builtin_offsetof(seq_pattern_t, lock) + (uint32_t)sizeof p->sc + own_n;
    const uint32_t ref_n = after ? fixed + 4u * after->nlocks : 0u;
    factory_bits_t b = {FACTORY_BITS + FACTORY[d].at, 0};
    uint32_t back = 0;                       /* how far back the last match was */
    int raw = 1;                             /* bytes as they are next */
    memset(p, 0, sizeof *p);                 /* (its locks' number is there before any of them is) */
#define THERE (i >= fixed + 4u * (p->nlocks < SEQ_LOCKS ? p->nlocks : SEQ_LOCKS))
    for (uint32_t i = 0; !THERE;) {
        uint32_t n, from_new;
        if (raw) {
            for (n = factory_number(&b); n && !THERE; n--, i++)
                *factory_byte(pat, own, i) = (uint8_t)factory_bits(&b, 8);
            if (THERE)
                break;
            raw = 0;
            from_new = factory_bit(&b);
        } else {
            from_new = factory_bit(&b);
            if (!from_new) {
                raw = 1;
                continue;
            }
        }
        if (from_new)
            back = (factory_number(&b) - 1u) * 128u + factory_bits(&b, 7) + 1u;
        if (!back || back > i + ref_n)
            return 0;
        for (n = factory_number(&b) + from_new; n && !THERE; n--, i++)
            *factory_byte(pat, own, i) = back <= i ? *factory_byte(pat, own, i - back)
                                                   : *factory_byte(ref, ref_own, ref_n + i - back);
    }
#undef THERE
    return bank_crc32(own, own_n, bank_crc32(p, sizeof *p, 0)) == FACTORY[d].crc;
}

/* a pattern's sum (FNV-1a) of what a demo sets: its swing, steps and locks (not the tempo it was saved with); a pattern
 * with a demo's sum is that demo, untouched */
static uint32_t demo_sum_of(const seq_pattern_t *p)
{
    uint32_t h = 2166136261u ^ p->swing;
    const uint8_t *b = (const uint8_t *)p->track;
    for (uint32_t i = 0; i < sizeof p->track; i++)
        h = (h ^ b[i]) * 16777619u;
    b = (const uint8_t *)p->lock;
    for (uint32_t i = 0; i < (uint32_t)(p->nlocks < SEQ_LOCKS ? p->nlocks : SEQ_LOCKS) * sizeof p->lock[0]; i++)
        h = (h ^ b[i]) * 16777619u;
    return h ^ p->nlocks;
}
