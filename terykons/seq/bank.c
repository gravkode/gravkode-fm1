#include "bank.h"
#include <stddef.h>
#include <string.h>
#include "plat.h"

_Static_assert(BANK_LO >= PLAT_DATA_LO && BANK_HI <= 0xD8000u, "the bank in the data area, below the store objects");
_Static_assert(BANK_DATA >= sizeof(bank_head_t) && BANK_DATA + sizeof(seq_pattern_t) <= BANK_SLOT,
               "a slot holds a header and a pattern");
_Static_assert(BANK_OWN_HEAD >= sizeof(bank_head_t) && BANK_OWN_HEAD + sizeof(bank_own_t) <= BANK_DATA,
               "both headers in a slot's first page");
_Static_assert(BANK_PATTERNS + 1u < BANK_SLOTS && BANK_SLOTS <= 127u, "slots to spare; a slot's number in an int8_t");

static uint8_t page[BANK_PAGE] __attribute__((aligned(4)));   /* a page on its way to the flash */

uint32_t bank_crc32(const void *p, uint32_t n, uint32_t crc)   /* zlib's CRC-32, 4 bits a step */
{
    static const uint32_t T[16] = {
        0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
        0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu};
    const uint8_t *b = p;
    uint32_t c = ~crc;
    while (n--) {
        c ^= *b++;
        c = (c >> 4) ^ T[c & 15u];
        c = (c >> 4) ^ T[c & 15u];
    }
    return ~c;
}

static uint32_t slot_off(uint32_t s) { return BANK_LO + s * BANK_SLOT; }

static const bank_head_t *head(uint32_t s) { return (const bank_head_t *)plat_data(slot_off(s)); }

static int head_ok(const bank_head_t *h)
{
    return h->magic == BANK_MAGIC && h->pattern <= BANK_CLIP &&
           (h->size == sizeof(seq_pattern_t) || h->size == SEQ_PATTERN_V067 || h->size == SEQ_PATTERN_V018) &&   /* (0.35: or as saved before its
                                                                                  * locks: seq_load finds none) */
           h->hcrc == bank_crc32(h, offsetof(bank_head_t, hcrc), 0);
}

static int erased(uint32_t s)            /* every byte 0xFF */
{
    const uint32_t *w = (const uint32_t *)plat_data(slot_off(s));
    for (uint32_t i = 0; i < BANK_SLOT / 4u; i++)
        if (w[i] != 0xFFFFFFFFu)
            return 0;
    return 1;
}

void bank_init(bank_t *b)
{
    int32_t newest = -1;
    memset(b, 0, sizeof *b);
    b->w_slot = b->e_slot = -1;
    for (uint32_t n = 0; n <= BANK_CLIP; n++)
        b->live[n] = -1;
    b->ok = plat_data(BANK_LO) != 0 && plat_data(BANK_HI - 1u) != 0;
    if (!b->ok)
        return;
    for (uint32_t s = 0; s < BANK_SLOTS; s++) {
        const bank_head_t *h = head(s);
        const uint8_t *data = (const uint8_t *)h + BANK_DATA;
        if (!head_ok(h) || bank_crc32(data, h->size, 0) != h->crc || !seq_valid((const seq_pattern_t *)data) ||
            (h->size >= SEQ_PATTERN_V067 && !seq_locks_valid((const seq_pattern_t *)data))) {
            b->state[s] = erased(s) ? BANK_FREE : BANK_STALE;   /* (a save cut short: to erase) */
            continue;
        }
        const int8_t was = b->live[h->pattern];
        if (was >= 0 && head((uint32_t)was)->seq > h->seq) {
            b->state[s] = BANK_STALE;        /* an older copy */
            continue;
        }
        if (was >= 0)
            b->state[was] = BANK_STALE;
        b->live[h->pattern] = (int8_t)s;
        b->state[s] = BANK_LIVE;
        if (newest < 0 || h->seq > b->seq) {
            b->seq = h->seq;
            newest = (int32_t)s;
        }
    }
    b->next = (uint32_t)(newest + 1) % BANK_SLOTS;
}

const seq_pattern_t *bank_pattern(const bank_t *b, uint32_t n)
{
    if (!b->ok || n > BANK_CLIP || b->live[n] < 0)
        return 0;
    return (const seq_pattern_t *)(plat_data(slot_off((uint32_t)b->live[n])) + BANK_DATA);
}

static const uint8_t *own_in_slot(uint32_t s, uint32_t *size)   /* (1.3) what a slot holds after its pattern; 0: nothing */
{
    const bank_own_t *o = (const bank_own_t *)plat_data(slot_off(s) + BANK_OWN_HEAD);
    const uint8_t *at = (const uint8_t *)plat_data(slot_off(s)) + BANK_DATA + sizeof(seq_pattern_t);
    if (head(s)->size != sizeof(seq_pattern_t) || o->magic != BANK_OWN_MAGIC || !o->size || o->size > BANK_OWN_MAX ||
        o->hcrc != bank_crc32(o, offsetof(bank_own_t, hcrc), 0) || o->crc != bank_crc32(at, o->size, 0))
        return 0;
    *size = o->size;
    return at;
}

const uint8_t *bank_own(const bank_t *b, uint32_t n, uint32_t *size)
{
    *size = 0;
    return b->ok && n <= BANK_CLIP && b->live[n] >= 0 ? own_in_slot((uint32_t)b->live[n], size) : 0;
}

int bank_is(const bank_t *b, uint32_t n, uint32_t crc)
{
    uint32_t own;
    if (!bank_pattern(b, n) || bank_own(b, n, &own))
        return 0;
    const bank_head_t *const h = head((uint32_t)b->live[n]);
    return h->size == sizeof(seq_pattern_t) && h->crc == crc;
}

uint32_t bank_count(const bank_t *b, uint32_t state)
{
    uint32_t k = 0;
    for (uint32_t s = 0; s < BANK_SLOTS; s++)
        k += b->state[s] == state || (state == BANK_STALE && b->state[s] == BANK_HALF);
    return k;
}

int bank_begin(bank_t *b, uint32_t n)
{
    if (!b->ok || bank_busy(b) || n > BANK_CLIP)
        return -1;
    for (uint32_t i = 0; i < BANK_SLOTS; i++) {
        const uint32_t s = (b->next + i) % BANK_SLOTS;
        if (b->state[s] != BANK_FREE)
            continue;
        b->state[s] = BANK_STALE;            /* (until its header is written: no pattern in it) */
        b->w_slot = (int8_t)s;
        b->w_pattern = (uint8_t)n;
        b->w_at = 0;
        b->w_moved = 0;
        b->w_crc = b->w_own_crc = 0;
        b->w_own = 0;
        b->w_own_n = 0;
        b->next = (s + 1u) % BANK_SLOTS;
        return 0;
    }
    return -1;
}

void bank_with(bank_t *b, const void *own, uint32_t n)
{
    b->w_own = n && n <= BANK_OWN_MAX ? own : 0;
    b->w_own_n = b->w_own ? n : 0u;
}

/* slot s holds pattern n whole (size bytes, CRC-32 crc), and (1.3) own_n bytes that go with it: its headers, the last
 * the commit; the older copy stale. 0, -1 failed */
static int commit(bank_t *b, uint32_t s, uint32_t n, uint32_t size, uint32_t crc, uint32_t own_n, uint32_t own_crc)
{
    bank_head_t h;
    if (own_n) {
        bank_own_t o = {.magic = BANK_OWN_MAGIC, .size = own_n, .crc = own_crc};
        o.hcrc = bank_crc32(&o, offsetof(bank_own_t, hcrc), 0);
        memcpy(page, &o, sizeof o);
        if (plat_data_write(slot_off(s) + BANK_OWN_HEAD, page, sizeof o))
            return -1;
    }
    h.magic = BANK_MAGIC;
    h.pattern = (uint16_t)n;
    h.size = (uint16_t)size;
    h.seq = b->seq + 1u;
    h.crc = crc;
    h.hcrc = bank_crc32(&h, offsetof(bank_head_t, hcrc), 0);
    memcpy(page, &h, sizeof h);
    if (plat_data_write(slot_off(s), page, sizeof h) || !head_ok(head(s)))
        return -1;
    b->seq = h.seq;
    if (b->live[n] >= 0)
        b->state[b->live[n]] = BANK_STALE;   /* its older copy */
    b->live[n] = (int8_t)s;
    b->state[s] = BANK_LIVE;
    return 0;
}

static int failed(bank_t *b)
{
    b->w_slot = -1;                          /* (its slot stays stale: erased later) */
    return -1;
}

int bank_step(bank_t *b, const seq_pattern_t *p, uint32_t pages)
{
    const uint32_t size = sizeof *p, all = size + b->w_own_n;
    if (!bank_busy(b))
        return -1;
    const uint32_t s = (uint32_t)b->w_slot, off = slot_off(s);
    for (; pages && b->w_at < all; pages--) {
        const int own = b->w_at >= size;     /* (1.3) the pattern, then what goes with it: each write within a page */
        uint32_t n = own ? all - b->w_at : size - b->w_at;
        if (n > BANK_PAGE - b->w_at % BANK_PAGE)
            n = BANK_PAGE - b->w_at % BANK_PAGE;
        memcpy(page, own ? b->w_own + (b->w_at - size) : (const uint8_t *)p + b->w_at, n);
        if (own)
            b->w_own_crc = bank_crc32(page, n, b->w_own_crc);
        else
            b->w_crc = bank_crc32(page, n, b->w_crc);
        if (plat_data_write(off + BANK_DATA + b->w_at, page, n))
            return failed(b);
        b->w_at = (uint16_t)(b->w_at + n);
    }
    if (b->w_at < all)
        return 0;
    if (b->w_moved) {
        b->w_slot = -1;                      /* (its slot stays stale) */
        return 1;
    }
    if (bank_crc32(plat_data(off + BANK_DATA), size, 0) != b->w_crc ||   /* read back: what the flash holds */
        (b->w_own_n && bank_crc32(plat_data(off + BANK_DATA + size), b->w_own_n, 0) != b->w_own_crc) ||
        commit(b, s, b->w_pattern, size, b->w_crc, b->w_own_n, b->w_own_crc))
        return failed(b);
    b->w_slot = -1;
    return 1;
}

int bank_tidy(bank_t *b)
{
    if (!b->ok)
        return 0;
    for (uint32_t s = 0; s < BANK_SLOTS; s++) {
        if ((int32_t)s == b->w_slot || (int32_t)s == b->e_slot ||
            (b->state[s] != BANK_STALE && b->state[s] != BANK_HALF))
            continue;
        const int half = b->state[s] == BANK_HALF;
        if (plat_data_erase(slot_off(s) + (half ? 0x1000u : 0u)))
            return 0;
        b->state[s] = half ? (erased(s) ? BANK_FREE : BANK_STALE) : BANK_HALF;
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------- (0.46) a pattern from a computer (files.c) --- */
uint32_t bank_size(const bank_t *b, uint32_t n)
{
    uint32_t own;
    if (!b->ok || n > BANK_CLIP || b->live[n] < 0)
        return 0;
    bank_own(b, n, &own);
    return head((uint32_t)b->live[n])->size + own;
}

void bank_ext_drop(bank_t *b)
{
    b->e_slot = -1;                          /* (its slot stays stale: erased later) */
}

int bank_ext_begin(bank_t *b, uint32_t n, uint32_t size)
{
    bank_ext_drop(b);
    if (!b->ok || n >= BANK_PATTERNS || (size != SEQ_PATTERN_V067 && size != SEQ_PATTERN_V018 &&
                                         (size < sizeof(seq_pattern_t) || size > sizeof(seq_pattern_t) + BANK_OWN_MAX)))
        return -1;
    for (;;) {
        for (uint32_t i = 0; i < BANK_SLOTS; i++) {
            const uint32_t s = (b->next + i) % BANK_SLOTS;
            if (b->state[s] != BANK_FREE)
                continue;
            b->state[s] = BANK_STALE;        /* (until its header is written: no pattern in it) */
            b->e_slot = (int8_t)s;
            b->e_pattern = (uint8_t)n;
            b->e_size = (uint16_t)size;
            b->next = (s + 1u) % BANK_SLOTS;
            return 0;
        }
        if (!bank_tidy(b))                   /* (stopped: room made now, a sector at a time) */
            return -1;
    }
}

int bank_ext_write(bank_t *b, uint32_t off, const uint8_t *src, uint32_t n)
{
    if (b->e_slot < 0 || off > b->e_size || n > b->e_size - off)
        return -1;
    const uint32_t at = slot_off((uint32_t)b->e_slot) + BANK_DATA;
    while (n) {
        uint32_t k = BANK_PAGE - off % BANK_PAGE;   /* (each write within a flash page) */
        if (k > n)
            k = n;
        memcpy(page, src, k);
        if (plat_data_write(at + off, page, k)) {
            bank_ext_drop(b);
            return -1;
        }
        off += k, src += k, n -= k;
    }
    return 0;
}

int bank_ext_commit(bank_t *b, uint32_t crc)
{
    if (b->e_slot < 0)
        return -1;
    const uint32_t s = (uint32_t)b->e_slot, all = b->e_size, own = all > sizeof(seq_pattern_t) ? all - (uint32_t)sizeof(seq_pattern_t) : 0u,
                   size = all - own;         /* (1.3: the pattern, then what goes with it) */
    const seq_pattern_t *p = (const seq_pattern_t *)plat_data(slot_off(s) + BANK_DATA);
    bank_ext_drop(b);
    if (bank_crc32(p, all, 0) != crc || !seq_valid(p) ||   /* (what the flash holds, and a pattern this firmware reads) */
        (size >= SEQ_PATTERN_V067 && !seq_locks_valid(p)))
        return -1;
    return commit(b, s, b->e_pattern, size, own ? bank_crc32(p, size, 0) : crc, own,
                  own ? bank_crc32((const uint8_t *)p + size, own, 0) : 0u);
}

int bank_remove(bank_t *b, uint32_t n)
{
    if (!b->ok || n > BANK_CLIP)
        return -1;
    for (uint32_t s = 0; s < BANK_SLOTS; s++) {   /* (its older copies too: none found at the next start) */
        if ((int32_t)s == b->w_slot || (int32_t)s == b->e_slot || !head_ok(head(s)) || head(s)->pattern != n)
            continue;
        if (plat_data_erase(slot_off(s)))
            return -1;
        b->state[s] = BANK_HALF;
    }
    b->live[n] = -1;
    b->seq++;                                /* (1.16: what was worked out from the patterns, as after a save) */
    return 0;
}
