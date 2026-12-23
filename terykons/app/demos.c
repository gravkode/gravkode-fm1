/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The factory music (1.7): six styles, a song each and a demo, which is the song's main pattern; composed in
 * terykons/music/ and kept packed (factory_packed.h, made by its pack.py, which tells the packing). Each is a pattern with
 * everything of its own: sounds, mixer, MASTER, effect, tempo. Unpacked into RAM one at a time, then saved as a pattern is
 * (patterns.c). */
#include "factory_packed.h"                  /* DEMOS, DEMO_NAME, DEMO_SHOWS, FACTORY .. */
#ifdef PLAT_HOST
#include "factory_bits.h"                    /* FACTORY_BITS: the simulator's and the browser's */
#endif
_Static_assert(DEMOS <= 6u, "the page's rows, the LIVE sets' keys");
#define DEMOS_OLD 5u
#define LOAD_MAX 16u                         /* the most patterns loaded at a time: a song's */

/* The five of 0.75 .. 1.6 (the first of them CLUB), in the new ones' order: the CRC-32 their slots hold (bank_head_t). A pattern with it, and nothing of its own, is one
 * of them as it came: GLO's DEMOS offers to put the new one in its place, never by itself */
static const uint32_t DEMO_OLD[DEMOS_OLD] = {0x1BCE5C06u, 0x03B9F3A6u, 0x1652BF7Au, 0x63FC92F4u, 0xBA764B9Fu};

#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static uint8_t demos_new = 0;            /* the simulator: a new FM-1 without them (its tests start empty);
                                          * "demos_new 1", then "power": as the FM-1 comes */
#else
#define demos_new 1
#endif

/* (1.8) The music's bits are not in the image, which was all but full: they lie in the flash's last sectors, past Wi-Fi's
 * (link.c). The package carries them (fm1.toml extras), and the update loader writes them after the app. Without them
 * (an update cut off at its very end) all plays as ever but nothing new loads, and DEMOS says so: installing again
 * brings them */
#define MUSIC_LO 0xF1000u
_Static_assert(MUSIC_LO >= PLAT_XDATA1_LO && MUSIC_LO + FACTORY_PAD + FACTORY_LEN <= PLAT_XDATA1_HI, "the music's sectors");
#ifdef PLAT_HOST
_Static_assert(sizeof FACTORY_BITS == FACTORY_LEN, "pack.py write");
static uint8_t music_flash = 0;              /* the simulator: 1 from its flash, as an FM-1 ("music_flash 1") */
#endif
static const uint8_t *factory_music(void)    /* the bits, checked; 0: not there */
{
    static uint8_t right;                    /* (once is enough: only an update writes there) */
    const uint8_t *const z = plat_data(MUSIC_LO + FACTORY_PAD);
#ifdef PLAT_HOST
    if (!music_flash)
        return FACTORY_BITS;
#endif
    if (!right && z)
        right = bank_crc32(z, FACTORY_LEN, 0) == FACTORY_CRC;
    return right ? z : 0;
}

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
 * its bytes are not what they must be (that one was changed), or the music is not there */
static int factory_unpack(uint32_t d, seq_pattern_t *p, uint8_t *own, uint32_t own_n, const seq_pattern_t *after,
                          const uint8_t *after_own)
{
    uint8_t *const pat = (uint8_t *)p, *const ref = (uint8_t *)(uintptr_t)after, *const ref_own = (uint8_t *)(uintptr_t)after_own;
    const uint32_t fixed = __builtin_offsetof(seq_pattern_t, lock) + (uint32_t)sizeof p->sc + own_n;
    const uint32_t ref_n = after ? fixed + 4u * after->nlocks : 0u;
    const uint8_t *const music = factory_music();
    if (!music)
        return 0;
    factory_bits_t b = {music + FACTORY[d].at, 0};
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
