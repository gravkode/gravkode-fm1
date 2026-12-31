/* Terykons' patterns in the flash (0.18): 16 of them in the data area (plat.h plat_data_*), 0x97000..0xD7000, in 32
 * slots of 8 KiB (two sectors) used in turn. A pattern is saved into an erased slot a page (256 bytes) at a time,
 * each with the interrupts off for well under a millisecond (the sound goes on), its header last: until then the
 * slot holds no pattern, so a save cut short loses nothing. Its older copy is then stale, to be erased (bank_tidy):
 * an erase stops the sound for tens of ms, so the app does it only while nothing sounds, and at power-on. With 15
 * slots more than patterns and the copy, 15 saves can be made before an erase is needed. (0.40) The copy (HOME +
 * OCT-, pasted with HOME + OCT+) is a pattern of its own, BANK_CLIP: older firmware finds no pattern in its slot and
 * erases it. (1.3) What the app keeps with a pattern (its own sounds and mixer: app/own.c) goes into the same slot after
 * it, with a header of its own (bank_own_t) after the slot's: a Terykons before reads the pattern alone, whole, and
 * leaves the rest out as it saves it. Main loop only. */
#pragma once
#include <stdint.h>
#include "seq.h"

#define BANK_PATTERNS 16u
#define BANK_CLIP BANK_PATTERNS          /* (0.40) the copy: one pattern more, after the 16 */
#define BANK_SLOTS 32u
#define BANK_SLOT 0x2000u                /* two 4 KiB sectors */
#define BANK_LO 0x97000u                 /* (plat.h PLAT_DATA_LO) .. 0xD7000; app.h's store objects from 0xD8000 */
#define BANK_HI (BANK_LO + BANK_SLOTS * BANK_SLOT)
#define BANK_DATA 0x100u                 /* a pattern's place in its slot: after the header's page */
#define BANK_PAGE 0x100u                 /* written a page at a time */
#define BANK_MAGIC 0x50415431u           /* "PAT1" */
#define BANK_OWN_HEAD 32u                /* (1.3) bank_own_t's place in the slot; the bytes it tells of, right after the
                                          * pattern (BANK_DATA + sizeof(seq_pattern_t)), BANK_OWN_MAX of them at most */
#define BANK_OWN_MAX (BANK_SLOT - BANK_DATA - (uint32_t)sizeof(seq_pattern_t))
#define BANK_OWN_MAGIC 0x314E574Fu       /* "OWN1" */

enum { BANK_FREE, BANK_LIVE, BANK_STALE, BANK_HALF };   /* a slot: erased; a pattern's newest copy; to erase; its
                                                         * first sector erased */

typedef struct {                         /* at a slot's start, written last */
    uint32_t magic;                      /* BANK_MAGIC */
    uint16_t pattern;                    /* 0..BANK_PATTERNS - 1 */
    uint16_t size;                       /* sizeof(seq_pattern_t); or SEQ_PATTERN_V018, saved before its locks */
    uint32_t seq;                        /* saves so far: the newest copy of a pattern wins */
    uint32_t crc;                        /* the pattern's (CRC-32) */
    uint32_t hcrc;                       /* the header's, up to here */
} bank_head_t;

typedef struct {                         /* (1.3) written before the slot's header, so that one still ends the save */
    uint32_t magic;                      /* BANK_OWN_MAGIC */
    uint32_t size;                       /* 1..BANK_OWN_MAX */
    uint32_t crc;                        /* theirs (CRC-32) */
    uint32_t hcrc;                       /* this header's, up to here */
} bank_own_t;

typedef struct {
    uint8_t ok;                          /* the flash can be read (plat_data) */
    uint8_t state[BANK_SLOTS];           /* BANK_* */
    int8_t live[BANK_PATTERNS + 1u];     /* each pattern's slot (and the copy's, BANK_CLIP); -1: none (an empty one) */
    uint32_t seq;                        /* the newest copy's */
    uint32_t next;                       /* where a save looks for a free slot first: in turn, to spread the wear */
    int8_t w_slot;                       /* a save under way: its slot (-1: none), its pattern, bytes written, CRC */
    uint8_t w_pattern;
    uint8_t w_moved;                     /* (1.16) set by the app: the pattern changed since bank_begin, part of what is
                                          * written is from before it, part from after (a lock's place moved: the locks out
                                          * of order). Written to its end, never the newest copy */
    uint16_t w_at;
    uint32_t w_crc;
    const uint8_t *w_own;                /* (1.3) what goes with it (bank_with), its size, its CRC */
    uint32_t w_own_n, w_own_crc;
    int8_t e_slot;                       /* (0.46) a pattern from a computer under way (bank_ext_*): its slot (-1: none),
                                          * its pattern, its size */
    uint8_t e_pattern;
    uint16_t e_size;
} bank_t;

void bank_init(bank_t *b);               /* what the flash holds (nothing erased) */
const seq_pattern_t *bank_pattern(const bank_t *b, uint32_t n);   /* pattern n (or BANK_CLIP), in the flash; 0: an
                                                                  * empty one */
uint32_t bank_count(const bank_t *b, uint32_t state);              /* slots in a state (BANK_HALF counts as STALE) */
int bank_begin(bank_t *b, uint32_t n);   /* a save of pattern n (or BANK_CLIP) into a free slot: 0, or -1 (none
                                          * free) */
/* the save under way: up to pages more of p (a copy made a page at a time: p may change meanwhile); 1 saved, 0 more
 * to do, -1 failed (the slot is left to erase) */
int bank_step(bank_t *b, const seq_pattern_t *p, uint32_t pages);
/* (1.3) after bank_begin: the save carries n bytes more (0: none; BANK_OWN_MAX at most), theirs until it is done */
void bank_with(bank_t *b, const void *own, uint32_t n);
const uint8_t *bank_own(const bank_t *b, uint32_t n, uint32_t *size);   /* (1.3) what was saved with pattern n (or
                                                                  * BANK_CLIP), in the flash, and its size; 0: nothing */
int bank_is(const bank_t *b, uint32_t n, uint32_t crc);   /* (1.7) pattern n saved with this CRC, and nothing with it */
static inline int bank_busy(const bank_t *b) { return b->w_slot >= 0; }
int bank_tidy(bank_t *b);                /* a stale sector erased: 1, or 0 (none to) */
/* (0.46) a pattern from a computer (the companion's files, files.c), apart from the app's own save (w_slot): its bytes
 * into a free slot as they come, the header last, as a save does. Stopped only: begin may erase stale sectors to make
 * room. bank_size: pattern n's bytes as saved (sizeof(seq_pattern_t), (1.3) and what goes with it after them, or
 * SEQ_PATTERN_V067, SEQ_PATTERN_V018), 0 none */
uint32_t bank_size(const bank_t *b, uint32_t n);
int bank_ext_begin(bank_t *b, uint32_t n, uint32_t size);   /* 0 ready; -1 (no room, a bad size) */
int bank_ext_write(bank_t *b, uint32_t off, const uint8_t *src, uint32_t n);   /* 0 written */
int bank_ext_commit(bank_t *b, uint32_t crc);   /* all of it came: 0 pattern n is it now; -1 not (left to erase) */
void bank_ext_drop(bank_t *b);           /* one begun and not committed: its slot left to erase */
int bank_remove(bank_t *b, uint32_t n);  /* pattern n empty: the header of every copy of it erased; 0 done */
uint32_t bank_crc32(const void *p, uint32_t n, uint32_t crc);   /* (crc: 0 to begin) */
