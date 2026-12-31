#include "seq.h"
#include <string.h>
#include "plat.h"                /* (PLAT_RAM_CODE) */

#define SEQ_RATE 44100u
#define SEQ_STEP_Q8_BPM (SEQ_RATE * 60u / 4u * 256u)   /* a 16th at 1 BPM, in samples x 256: 169344000 */
#define SEQ_FAR 0x7FFFFFFF
#define ARP_KEPT (SEQ_FAR - 1)              /* rel_q8: a key's note, the key let go, kept by HOLD */
#define SEQ_EXT_TIMEOUT (SEQ_RATE / 2u)                /* no clock in for half a second: the tempo is ours again */

static void step_defaults(seq_step_t *t)
{
    memset(t, 0, sizeof *t);
    t->n = 1;
    t->note[0] = 60;
    t->vel = 100;
    t->len = 1;
}

void seq_defaults(seq_pattern_t *p)
{
    memset(p, 0, sizeof *p);
    p->magic = SEQ_MAGIC;
    p->drum_magic = SEQ_MAGIC_DRUMS;
    p->bpm = 120;
    p->swing = SEQ_SWING_MIN;
    for (uint32_t k = 0; k < SEQ_TRACKS; k++) {
        p->sc[k] = (sidechain_t)SC_DEFAULT;
        p->track[k].length = SEQ_PAGE;
        for (uint32_t i = 0; i < SEQ_STEPS; i++)
            step_defaults(&p->track[k].step[i]);
    }
}

static int steps_valid(const seq_step_t *step, uint32_t length)
{
    if (length < 1u || length > SEQ_STEPS)
        return 0;
    for (uint32_t i = 0; i < SEQ_STEPS; i++) {
        const seq_step_t *t = &step[i];
        if (t->on > 1u || t->n < 1u || t->n > SEQ_NOTES || t->vel < 1u || t->vel > 127u || t->len < 1u ||
            t->len > SEQ_STEPS)
            return 0;
        for (uint32_t k = 0; k < t->n; k++)
            if (t->note[k] > 127u)
                return 0;
    }
    return 1;
}

static int swing_valid(uint32_t swing)   /* a track's: 0 (the pattern's) or its own */
{
    return swing == 0u || (swing >= SEQ_SWING_MIN && swing <= SEQ_SWING_MAX);
}

int seq_valid(const seq_pattern_t *p)
{
    if (p->magic != SEQ_MAGIC || p->drum_magic != SEQ_MAGIC_DRUMS || p->bpm < SEQ_BPM_MIN || p->bpm > SEQ_BPM_MAX ||
        p->swing < SEQ_SWING_MIN || p->swing > SEQ_SWING_MAX)
        return 0;
    for (uint32_t k = 0; k < SEQ_TRACKS; k++)
        if (!steps_valid(p->track[k].step, p->track[k].length) || !swing_valid(p->track[k].swing))
            return 0;
    return 1;
}

/* ------------------------------------------------------------------ the parameter locks (0.35) --- */
_Static_assert(SEQ_PATTERN_V067 == 6192u, "0.35..0.67 pattern layout");
_Static_assert(SEQ_PATTERN_V018 == 4140u, "the pattern before its locks, as 0.18..0.34 saved it");

_Static_assert(SEQ_LK_PARAMS <= 32, "a step's locks a bit each in seq_lock_mask's 32");

static int lock_param_ok(uint32_t key)   /* a step's knob, or (0.62) a pattern's on step 0, no step's own */
{
    const uint32_t q = SEQ_LOCK_PARAM(key);
    if (q < SEQ_LK_PARAMS)
        return 1;
    return q >= SEQ_LK_ALL && q - SEQ_LK_ALL < SEQ_LK_PARAMS && !SEQ_LK_OWN(q - SEQ_LK_ALL) &&
           (key >> 4 & 63u) == 0u;
}

int seq_locks_valid(const seq_pattern_t *p)
{
    if (p->nlocks > SEQ_LOCKS)
        return 0;
    for (uint32_t i = 0; i < p->nlocks; i++) {
        const uint32_t k = p->lock[i].key;
        if (!lock_param_ok(k) || p->lock[i].value > 100u ||
            (i && k <= p->lock[i - 1u].key))
            return 0;
    }
    return 1;
}

/* (0.62) a step and its knob as the key has them: SEQ_STEP_ALL, the pattern's lock, on step 0 past the steps' knobs */
static int lock_where(uint32_t *step, uint32_t *param)
{
    if (*param >= SEQ_LK_PARAMS)
        return 0;
    if (*step == SEQ_STEP_ALL) {
        if (SEQ_LK_OWN(*param))
            return 0;
        *step = 0;
        *param += SEQ_LK_ALL;
        return 1;
    }
    return *step < SEQ_STEPS;
}

static uint32_t lock_at(const seq_pattern_t *p, uint16_t key)   /* the first lock at key or after it */
{
    uint32_t lo = 0, hi = p->nlocks;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2u;
        if (p->lock[mid].key < key)
            lo = mid + 1u;
        else
            hi = mid;
    }
    return lo;
}

int seq_lock_get(const seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t param)
{
    if (!lock_where(&step, &param))
        return -1;
    const uint16_t key = SEQ_LOCK_KEY(track, step, param);
    const uint32_t i = lock_at(p, key);
    if (i >= p->nlocks || p->lock[i].key != key || (SEQ_LK_OWN(param) && !p->lock[i].value))
        return -1;                       /* (1.2: a COND or SLIDE there for its second byte alone) */
    return (int)p->lock[i].value;
}

static void lock_insert(seq_pattern_t *p, uint32_t i, uint16_t key)   /* (there is room) at i, its value and rsv 0 */
{
    memmove(&p->lock[i + 1u], &p->lock[i], (p->nlocks - i) * sizeof p->lock[0]);
    p->nlocks++;
    p->lock[i] = (seq_lock_t){.key = key};
}

static void lock_remove(seq_pattern_t *p, uint32_t i)
{
    memmove(&p->lock[i], &p->lock[i + 1u], (p->nlocks - i - 1u) * sizeof p->lock[0]);
    p->nlocks--;
}

int seq_lock_set(seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t param, int32_t value)
{
    if (track >= SEQ_TRACKS || !lock_where(&step, &param))
        return -1;
    const uint16_t key = SEQ_LOCK_KEY(track, step, param);
    const uint32_t i = lock_at(p, key);
    const int here = i < p->nlocks && p->lock[i].key == key;
    if (value < 0 || (!value && SEQ_LK_OWN(param))) {   /* removed */
        if (here && SEQ_LK_OWN(param) && p->lock[i].rsv)
            p->lock[i].value = 0;        /* (1.2: its second byte, the step's MICRO or RATCHET, stays) */
        else if (here)
            lock_remove(p, i);
        return 0;
    }
    if (!here) {
        if (p->nlocks >= SEQ_LOCKS)
            return -1;
        lock_insert(p, i, key);
    }
    p->lock[i].value = (uint8_t)(value > 100 ? 100 : value);
    return 0;
}

int seq_lock_set_sound(seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t engine, int32_t id)
{
    if (id < 0)
        return seq_lock_set(p, track, step, SEQ_LK_SOUND, -1);
    if (id > 100 || engine > 255u || seq_lock_set(p, track, step, SEQ_LK_SOUND, id))
        return -1;
    uint32_t param = SEQ_LK_SOUND;
    (void)lock_where(&step, &param);
    p->lock[lock_at(p, SEQ_LOCK_KEY(track, step, param))].rsv = (uint8_t)engine;
    return 0;
}

int seq_lock_sound(const seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t *engine)
{
    uint32_t param = SEQ_LK_SOUND;
    if (!lock_where(&step, &param))
        return -1;
    const uint16_t key = SEQ_LOCK_KEY(track, step, param);
    const uint32_t i = lock_at(p, key);
    if (i >= p->nlocks || p->lock[i].key != key)
        return -1;
    if (engine)
        *engine = p->lock[i].rsv;
    return p->lock[i].value;
}

/* (1.2) one half of a step's timing: the second byte of its lock param (COND's: MICRO, SLIDE's: RATCHET) */
static uint32_t half_get(const seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t param)
{
    const uint16_t key = SEQ_LOCK_KEY(track, step, param);
    const uint32_t i = step < SEQ_STEPS ? lock_at(p, key) : p->nlocks;
    return i < p->nlocks && p->lock[i].key == key ? p->lock[i].rsv : 0u;
}

static void half_set(seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t param, uint32_t v)   /* (there is room) */
{
    const uint16_t key = SEQ_LOCK_KEY(track, step, param);
    uint32_t i = lock_at(p, key);
    if (i >= p->nlocks || p->lock[i].key != key) {
        if (!v)
            return;
        lock_insert(p, i, key);
    }
    p->lock[i].rsv = (uint8_t)v;
    if (!v && !p->lock[i].value)
        lock_remove(p, i);
}

int seq_lock_set_time(seq_pattern_t *p, uint32_t track, uint32_t step, int32_t micro, uint32_t ratchet)
{
    if (track >= SEQ_TRACKS || step >= SEQ_STEPS || micro < -SEQ_MICRO_MAX || micro > SEQ_MICRO_MAX ||
        (ratchet > SEQ_RATCHET_MAX && ratchet != SEQ_FLAM))
        return -1;
    const uint32_t m = micro ? (uint32_t)(micro + SEQ_MICRO_MAX + 1) : 0u,
                   r = ratchet == SEQ_FLAM ? 1u : ratchet < 2u ? 0u : ratchet;
    const uint32_t mask = seq_lock_mask(p, track, step, 0);
    const uint32_t more = (m && !(mask >> SEQ_LK_COND & 1u)) + (r && !(mask >> SEQ_LK_SLIDE & 1u));
    if (p->nlocks + more > SEQ_LOCKS)
        return -1;
    half_set(p, track, step, SEQ_LK_COND, m);
    half_set(p, track, step, SEQ_LK_SLIDE, r);
    return 0;
}

int32_t seq_lock_time(const seq_pattern_t *p, uint32_t track, uint32_t step, uint32_t *ratchet)
{
    if (ratchet) {
        const uint32_t n = half_get(p, track, step, SEQ_LK_SLIDE);
        *ratchet = !n ? 1u : n == 1u ? SEQ_FLAM : n > SEQ_RATCHET_MAX ? SEQ_RATCHET_MAX : n;
    }
    const uint32_t m = half_get(p, track, step, SEQ_LK_COND);
    return m && m <= 2u * SEQ_MICRO_MAX + 1u ? (int32_t)m - SEQ_MICRO_MAX - 1 : 0;
}

static void lock_cut(seq_pattern_t *p, uint32_t lo, uint32_t hi)   /* the locks with keys lo..hi out */
{
    const uint32_t a = lock_at(p, (uint16_t)lo);
    uint32_t b = a;
    while (b < p->nlocks && p->lock[b].key <= hi)
        b++;
    memmove(&p->lock[a], &p->lock[b], (p->nlocks - b) * sizeof p->lock[0]);
    p->nlocks = (uint16_t)(p->nlocks - (b - a));
}

void seq_lock_clear(seq_pattern_t *p, uint32_t track, int32_t step)
{
    for (uint32_t bank = 0; bank < SEQ_LOCK_BANKS; bank++)   /* (0.53: each bank's run) */
        lock_cut(p, SEQ_LOCK_KEY(track, step < 0 ? 0 : step, bank * 16u),
                 SEQ_LOCK_KEY(track, step < 0 ? SEQ_STEPS - 1u : (uint32_t)step, bank * 16u + 15u));
}

uint32_t seq_lock_mask(const seq_pattern_t *p, uint32_t track, uint32_t step, uint8_t *val)
{
    uint32_t mask = 0;
    for (uint32_t bank = 0; bank < SEQ_LOCK_BANKS; bank++) {   /* (0.53: each bank's run) */
        const uint32_t run = SEQ_LOCK_KEY(track, step, bank * 16u) >> 4;
        for (uint32_t i = lock_at(p, SEQ_LOCK_KEY(track, step, bank * 16u));
             i < p->nlocks && (uint32_t)p->lock[i].key >> 4 == run; i++) {
            const uint32_t q = SEQ_LOCK_PARAM(p->lock[i].key);
            mask |= 1u << q;
            if (val)
                val[q] = p->lock[i].value;
        }
    }
    return mask;
}

uint32_t seq_lock_mask_all(const seq_pattern_t *p, uint32_t track, uint8_t *val)
{
    uint32_t mask = 0;
    for (uint32_t bank = SEQ_LK_ALL / 16u; bank < (SEQ_LK_ALL + SEQ_LK_PARAMS + 15u) / 16u; bank++) {
        const uint32_t run = SEQ_LOCK_KEY(track, 0u, bank * 16u) >> 4;
        for (uint32_t i = lock_at(p, SEQ_LOCK_KEY(track, 0u, bank * 16u));
             i < p->nlocks && (uint32_t)p->lock[i].key >> 4 == run; i++) {
            const uint32_t q = SEQ_LOCK_PARAM(p->lock[i].key) - SEQ_LK_ALL;
            if (q >= SEQ_LK_PARAMS)
                continue;
            mask |= 1u << q;
            if (val)
                val[q] = p->lock[i].value;
        }
    }
    return mask;
}

void seq_lock_clear_all(seq_pattern_t *p, uint32_t track)
{
    for (uint32_t bank = SEQ_LK_ALL / 16u; bank < (SEQ_LK_ALL + SEQ_LK_PARAMS + 15u) / 16u; bank++)
        lock_cut(p, SEQ_LOCK_KEY(track, 0u, bank * 16u), SEQ_LOCK_KEY(track, 0u, bank * 16u + 15u));
}

/* (0.77) the run of one track's locks in one bank of keys: [*a, return) in p */
static uint32_t lock_run(const seq_pattern_t *p, uint32_t bank, uint32_t track, uint32_t *a)
{
    const uint16_t lo = (uint16_t)(bank << 13 | track << 10);
    uint32_t b = *a = lock_at(p, lo);
    while (b < p->nlocks && (uint32_t)p->lock[b].key >> 10 == (uint32_t)lo >> 10)
        b++;
    return b;
}

/* (0.77) track st of src into track dt of p: its steps, LENGTH, SWING, SPEED and its locks (its ALL locks too), dt's
 * own gone; dt's two bytes of the pattern's effect (fx) and the pattern's sidechain stay. src is another pattern
 * (the copy's, in the flash). -1: its locks don't fit (p unchanged) */
int seq_track_put(seq_pattern_t *p, uint32_t dt, const seq_pattern_t *src, uint32_t st)
{
    if (dt >= SEQ_TRACKS || st >= SEQ_TRACKS || src == p)
        return -1;
    uint32_t n = p->nlocks;
    for (uint32_t bank = 0; bank < 8u; bank++) {   /* (each bank's runs: what the locks come to) */
        uint32_t a, sa;
        n = n - (lock_run(p, bank, dt, &a) - a) + (lock_run(src, bank, st, &sa) - sa);
    }
    if (n > SEQ_LOCKS)
        return -1;
    /* dt's runs out first, in every bank: put in bank by bank over them, a bank that grew before a later one shrank
     * went past SEQ_LOCKS, over what lies after the locks (0.77 to 1.6.0) */
    for (uint32_t bank = 0; bank < 8u; bank++)
        lock_cut(p, bank << 13 | dt << 10, bank << 13 | dt << 10 | 0x3FFu);
    for (uint32_t bank = 0; bank < 8u; bank++) {   /* st's in: a run's keys keep their order with the track's bits changed */
        const uint32_t a = lock_at(p, (uint16_t)(bank << 13 | dt << 10));
        uint32_t sa;
        const uint32_t m = lock_run(src, bank, st, &sa) - sa;
        memmove(&p->lock[a + m], &p->lock[a], (p->nlocks - a) * sizeof p->lock[0]);
        p->nlocks = (uint16_t)(p->nlocks + m);
        for (uint32_t i = 0; i < m; i++) {
            p->lock[a + i] = src->lock[sa + i];
            p->lock[a + i].key = (uint16_t)((p->lock[a + i].key & ~(7u << 10)) | dt << 10);
        }
    }
    seq_track_t *d = &p->track[dt];
    const seq_track_t *s = &src->track[st];
    d->length = s->length;
    d->swing = s->swing;
    memcpy(d->step, s->step, sizeof d->step);
    p->speed = (uint16_t)((p->speed & ~(3u << 2u * dt)) | (src->speed >> 2u * st & 3u) << 2u * dt);
    return 0;
}

int seq_track_empty(const seq_pattern_t *p, uint32_t t)
{
    for (uint32_t i = 0; i < SEQ_STEPS; i++)
        if (p->track[t].step[i].on)
            return 0;
    for (uint32_t i = 0; i < p->nlocks; i++)
        if (SEQ_LOCK_TRACK(p->lock[i].key) == t)
            return 0;
    return 1;
}

int seq_track_reset(seq_pattern_t *p, uint32_t t, int put)
{
    seq_track_t *const k = &p->track[t];
    const uint32_t speed = 3u << 2u * t;
    const int d = k->length != SEQ_PAGE || k->swing || (p->speed & speed);
    if (put) {
        k->length = SEQ_PAGE;
        k->swing = 0;
        p->speed = (uint16_t)(p->speed & ~speed);
        for (uint32_t i = 0; i < SEQ_STEPS; i++)
            step_defaults(&k->step[i]);
    }
    return d;
}

/* (0.77) track t's LENGTH doubled: its steps 1..LENGTH again after them, their locks with them (over what the steps
 * past the length held); its ALL locks as they are. -1: longer than SEQ_STEPS, or its locks don't fit (p unchanged) */
int seq_track_double(seq_pattern_t *p, uint32_t t)
{
    if (t >= SEQ_TRACKS)
        return -1;
    const uint32_t len = p->track[t].length;
    if (!len || 2u * len > SEQ_STEPS)
        return -1;
    uint32_t n = p->nlocks;
    for (uint32_t bank = 0; bank < SEQ_LK_ALL / 16u; bank++) {   /* (the steps' banks; not the ALL locks') */
        uint32_t a;
        const uint32_t b = lock_run(p, bank, t, &a);
        for (uint32_t i = a; i < b; i++) {
            const uint32_t s = (uint32_t)p->lock[i].key >> 4 & 63u;
            n += s < len ? 1u : s < 2u * len ? (uint32_t)-1 : 0u;
        }
    }
    if (n > SEQ_LOCKS)
        return -1;
    for (uint32_t bank = 0; bank < SEQ_LK_ALL / 16u; bank++)   /* (first those they go over, in every bank: seq_track_put) */
        lock_cut(p, bank << 13 | t << 10 | len << 4, bank << 13 | t << 10 | (2u * len - 1u) << 4 | 15u);
    for (uint32_t bank = 0; bank < SEQ_LK_ALL / 16u; bank++) {
        uint32_t a;
        const uint32_t b = lock_run(p, bank, t, &a);
        uint32_t k = a;                          /* [a, k): the steps before len; their copies take [k, k + m) */
        while (k < b && ((uint32_t)p->lock[k].key >> 4 & 63u) < len)
            k++;
        const uint32_t m = k - a;
        memmove(&p->lock[k + m], &p->lock[k], (p->nlocks - k) * sizeof p->lock[0]);
        p->nlocks = (uint16_t)(p->nlocks + m);
        for (uint32_t i = 0; i < m; i++) {
            p->lock[k + i] = p->lock[a + i];
            p->lock[k + i].key = (uint16_t)(p->lock[k + i].key + (len << 4));
        }
    }
    memcpy(&p->track[t].step[len], &p->track[t].step[0], len * sizeof p->track[t].step[0]);
    p->track[t].length = (uint8_t)(2u * len);
    return 0;
}

/* (0.62) the conditions: A:B's pairs in order (SEQ_COND_RATIO ..) */
static const uint8_t COND_A[SEQ_COND_RATIOS] = {1, 2, 1, 2, 3, 1, 2, 3, 4, 1, 2, 3, 4, 5, 6, 7, 8};
static const uint8_t COND_B[SEQ_COND_RATIOS] = {2, 2, 3, 3, 3, 4, 4, 4, 4, 8, 8, 8, 8, 8, 8, 8, 8};

int seq_cond_pass(seq_t *s, uint32_t track, uint32_t cond)
{
    if (cond == 0u || cond > SEQ_COND_MAX || track >= SEQ_TRACKS)
        return 1;
    if (cond <= SEQ_COND_PROB) {         /* (xorshift: the same chances each time from power-on) */
        uint32_t x = s->rnd ? s->rnd : 0x9E3779B9u;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        s->rnd = x;
        return x % 100u < cond * 5u;
    }
    if (cond >= SEQ_COND_FILL)           /* (1.2) */
        return (s->fill != 0u) == (cond == SEQ_COND_FILL);
    if (cond >= SEQ_COND_FIRST)
        return (s->rounds[track] == 0u) == (cond == SEQ_COND_FIRST);
    const uint32_t r = cond - SEQ_COND_RATIO;
    return s->rounds[track] % COND_B[r] == (uint32_t)COND_A[r] - 1u;
}

void seq_cond_text(uint32_t cond, char *t)
{
    uint32_t n = 0;
    if (cond == 0u || cond > SEQ_COND_MAX) {
        memcpy(t, "ALWAYS", 7);
        return;
    }
    if (cond >= SEQ_COND_FILL) {
        memcpy(t, cond == SEQ_COND_FILL ? "FILL" : "NOT FILL", cond == SEQ_COND_FILL ? 5u : 9u);
        return;
    }
    if (cond >= SEQ_COND_FIRST) {
        memcpy(t, cond == SEQ_COND_FIRST ? "1ST" : "NOT 1ST", cond == SEQ_COND_FIRST ? 4u : 8u);
        return;
    }
    if (cond <= SEQ_COND_PROB) {
        const uint32_t pc = cond * 5u;
        if (pc >= 10u)
            t[n++] = (char)('0' + pc / 10u);
        t[n++] = (char)('0' + pc % 10u);
        t[n++] = '%';
    } else {
        t[n++] = (char)('0' + COND_A[cond - SEQ_COND_RATIO]);
        t[n++] = ':';
        t[n++] = (char)('0' + COND_B[cond - SEQ_COND_RATIO]);
    }
    t[n] = 0;
}

/* the records lie in the pattern as saved: its head the synth tracks', its tail the drums' */
_Static_assert(sizeof(seq_record_t) == __builtin_offsetof(seq_pattern_t, track[SEQ_S_TRACKS]) &&
               __builtin_offsetof(seq_record_t, track) == __builtin_offsetof(seq_pattern_t, track) &&
               sizeof(seq_drum_record_t) ==
                   SEQ_PATTERN_V018 - __builtin_offsetof(seq_pattern_t, track[SEQ_S_TRACKS]) &&
               __builtin_offsetof(seq_drum_record_t, magic) == __builtin_offsetof(seq_pattern_t, drum_magic) -
                                                                   __builtin_offsetof(seq_pattern_t, track[SEQ_S_TRACKS]),
               "a pattern's records, where they lie in it");
_Static_assert(sizeof(seq_record_t) <= 3840u && sizeof(seq_drum_record_t) <= 3840u, "each fits a store object");

int seq_from_record(const seq_record_t *r, seq_pattern_t *p)
{
    if (r->magic != SEQ_MAGIC || r->bpm < SEQ_BPM_MIN || r->bpm > SEQ_BPM_MAX || r->swing < SEQ_SWING_MIN ||
        r->swing > SEQ_SWING_MAX)
        return 0;
    for (uint32_t k = 0; k < SEQ_S_TRACKS; k++)
        if (!steps_valid(r->track[k].step, r->track[k].length) || !swing_valid(r->track[k].swing))
            return 0;
    p->bpm = r->bpm;
    p->swing = r->swing;
    memcpy(p->track, r->track, sizeof r->track);
    return 1;
}

int seq_from_drum_record(const seq_drum_record_t *d, seq_pattern_t *p)
{
    if (d->magic != SEQ_MAGIC_DRUMS)
        return 0;
    for (uint32_t k = 0; k < SEQ_TRACKS - SEQ_S_TRACKS; k++)
        if (!steps_valid(d->track[k].step, d->track[k].length) || !swing_valid(d->track[k].swing))
            return 0;
    memcpy(&p->track[SEQ_S_TRACKS], d->track, sizeof d->track);
    return 1;
}

int seq_from_v1(const seq_pattern_v1_t *v1, seq_pattern_t *p)
{
    if (v1->magic != SEQ_MAGIC_V1 || v1->bpm < SEQ_BPM_MIN || v1->bpm > SEQ_BPM_MAX ||
        v1->swing < SEQ_SWING_MIN || v1->swing > SEQ_SWING_MAX || !steps_valid(v1->step, v1->length))
        return 0;
    seq_defaults(p);
    p->bpm = v1->bpm;
    p->swing = v1->swing;
    p->track[0].length = v1->length;
    memcpy(p->track[0].step, v1->step, sizeof p->track[0].step);
    return 1;
}

void seq_init(seq_t *s)
{
    memset(s, 0, sizeof *s);
    seq_defaults(&s->pat);
    s->bpm = 120;
    s->next = SEQ_NO_PATTERN;
    for (uint32_t k = 0; k < SEQ_TRACKS; k++) {
        s->step[k] = -1;
        s->pend[k][0].at_q8 = s->pend[k][1].at_q8 = SEQ_FAR;
        s->early[k] = 0;
    }
    s->due_q8 = SEQ_FAR;
    s->ext_step_q8 = (int32_t)(SEQ_STEP_Q8_BPM / 120u);
    for (uint32_t k = 0; k < SEQ_S_TRACKS; k++) {   /* (0.34) the arps: none running */
        s->arp[k].free_q8 = SEQ_FAR;
        s->arp[k].last = 0xFFu;
        s->arp[k].rnd = 0x2545F491u + k;
    }
}

/* a straight step, by the song's tempo or the clock in's */
static inline __attribute__((always_inline)) int32_t straight_q8(const seq_t *s)
{
    return s->lk ? s->lk_step_q8 : s->ext ? s->ext_step_q8 : (int32_t)(SEQ_STEP_Q8_BPM / s->bpm);
}

/* (0.25) the steps come on a straight grid; a track's swing puts the second of each pair later: by (2 x swing - 100)
 * % of a step (its first takes swing % of the pair), less than half a step (5644800 x 50: within 32 bits) */
static int32_t swing_q8(const seq_t *s, uint32_t track, uint32_t count)
{
    if (!(count & 1u))
        return 0;
    return straight_q8(s) * (int32_t)(2u * seq_track_swing(&s->pat, track) - 100u) / 100;
}

int32_t seq_step_q8(const seq_t *s) { return straight_q8(s); }

uint32_t seq_bpm(const seq_t *s)
{
    const uint32_t q8 = (uint32_t)straight_q8(s);
    return (SEQ_STEP_Q8_BPM + q8 / 2u) / q8;     /* (1.0: to the nearest. A clock of 128 measured 127.94, was 127) */
}

int seq_bpm_off(const seq_t *s, uint32_t shown)
{
    const float off = (float)SEQ_STEP_Q8_BPM / (float)straight_q8(s) - (float)shown;
    return off > 0.6f || off < -0.6f;
}

int32_t seq_quantize(const seq_t *s, uint32_t track, int *ahead, int32_t *micro)
{
    *ahead = 0;
    if (micro)
        *micro = 0;
    if (!s->playing || track >= SEQ_TRACKS)
        return -1;
    const int32_t step = s->step[track];
    const uint32_t length = s->pat.track[track].length ? s->pat.track[track].length : 1u;
    if (s->count_in)                     /* counting in: not yet */
        return -1;
    if (step < 0 && !s->start_due) {     /* started, its first step not yet played: that one, ahead */
        *ahead = 1;
        return 0;
    }
    const int32_t st = straight_q8(s);
    int late;                            /* past the step's first half */
    int32_t in;                          /* into the 16th playing */
    if (s->ext) {                        /* by the clock in: 6 ticks a step, the step's on the first */
        const uint32_t tick = s->ext_ticks ? (s->ext_ticks - 1u) % SEQ_CLOCKS_PER_STEP : 0;
        const int32_t tick_q8 = st / (int32_t)SEQ_CLOCKS_PER_STEP, more = (int32_t)(s->ext_quiet << 8);
        late = tick >= SEQ_CLOCKS_PER_STEP / 2u;
        in = (int32_t)tick * tick_q8 + (more < tick_q8 ? more : tick_q8);
        if (s->due_q8 != SEQ_FAR) {      /* (1.15: its clock just in, this block's still to play: the next one's start) */
            late = 1;
            in = st;
        }
    } else {                             /* by the time to the next step (a straight one) */
        late = s->due_q8 != SEQ_FAR && s->due_q8 * 2 < st;
        in = s->due_q8 < st ? st - s->due_q8 : 0;
    }
    const uint32_t div = step >= 0 ? seq_track_div(&s->pat, track) : 1u;
    const uint32_t at = ((uint32_t)s->sub[track] + div - 1u) % div;
    if (div > 1u)                        /* (0.62) a slower track: in its step's second half by its 16ths (at: the
                                          * one playing) */
        late = 2u * at + (uint32_t)late >= div;
    if (micro) {                         /* (1.15) from the step playing, and from the next (below 0: before it) */
        int32_t from = in + (int32_t)at * st, to = from - (int32_t)div * st;
        if (step >= 0) {
            const uint32_t pos = s->pat_steps - 1u - at, next = pos + div;
            from -= swing_q8(s, track, pos);
            to -= swing_q8(s, track, next < seq_length(&s->pat) ? next : 0u);
        }
        late = from > -to;
        const int32_t off = late ? to : from, unit = st / 100;
        *micro = (off + (off < 0 ? -unit : unit) / 2) / unit;
        *micro = *micro < -SEQ_MICRO_MAX ? -SEQ_MICRO_MAX : *micro > SEQ_MICRO_MAX ? SEQ_MICRO_MAX : *micro;
    }
    if (step < 0)                        /* the count-in's last step: late in it, the first step's */
        return late ? (*ahead = 1, 0) : -1;
    if (!late)
        return step;
    *ahead = 1;
    return (int32_t)(((uint32_t)step + 1u) % length);
}

void seq_heard(seq_t *s, uint32_t track, uint32_t step, int ahead)
{
    if (ahead)
        s->skip[track] = (uint8_t)(step + 1u);
    if (ahead || s->early[track] != step + 1u)   /* (the one waiting is next round's: it plays) */
        for (uint32_t i = 0; i < 2u; i++)
            if (!s->pend[track][i].rep && s->pend[track][i].step == step)   /* (swung, or its MICRO: later) */
                s->pend[track][i].at_q8 = SEQ_FAR;
}

static inline __attribute__((always_inline)) void put(seq_event_t *ev, uint32_t *ne, uint32_t max, int32_t at_q8, uint8_t type, uint8_t note, uint8_t vel,
                uint8_t track)
{
    if (*ne >= max)
        return;
    uint32_t at = (uint32_t)(at_q8 < 0 ? 0 : at_q8) >> 8;
    ev[*ne].at = (uint16_t)(at / SEQ_GRID * SEQ_GRID);
    ev[*ne].type = type;
    ev[*ne].note = note;
    ev[*ne].vel = vel;
    ev[*ne].track = track;
    (*ne)++;
}

static void arp_remove(seq_arp_t *a, uint32_t i);

static void all_off(seq_t *s, seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    for (uint32_t k = 0; k < SEQ_S_TRACKS; k++)   /* (1.2) the steps' notes the arps hold: let go too (an arp played on
                                              * after STOP to the end of a long step's length); the keys' stay */
        for (uint32_t i = 0; i < s->arp[k].n;)
            if (s->arp[k].rel_q8[i] < ARP_KEPT)
                arp_remove(&s->arp[k], i);
            else
                i++;
    for (uint32_t i = 0; i < s->nsounding; i++)
        put(ev, ne, max, 0, SEQ_EV_OFF, s->sounding[i].note, 0, s->sounding[i].track);
    s->nsounding = 0;
}

static void steps_reset(seq_t *s)
{
    for (uint32_t k = 0; k < SEQ_TRACKS; k++) {
        s->step[k] = -1;
        s->skip[k] = 0;
        s->pend[k][0].at_q8 = s->pend[k][1].at_q8 = SEQ_FAR;
        s->early[k] = 0;
        s->sub[k] = 0;
        s->rounds[k] = 0;
    }
    s->pat_steps = 0;
}

static int track_has_steps(const seq_track_t *tr)
{
    for (uint32_t i = 0; i < tr->length && i < SEQ_STEPS; i++)
        if (tr->step[i].on)
            return 1;
    return 0;
}

int seq_has_steps(const seq_pattern_t *p)
{
    for (uint32_t k = 0; k < SEQ_TRACKS; k++)
        if (track_has_steps(&p->track[k]))
            return 1;
    return 0;
}

uint32_t seq_length(const seq_pattern_t *p)   /* (0.62: in the song's 16ths, a slower track's steps longer) */
{
    uint32_t n = 0;
    for (uint32_t k = 0; k < SEQ_TRACKS; k++)
        if (p->track[k].length * seq_track_div(p, k) > n && track_has_steps(&p->track[k]))
            n = p->track[k].length * seq_track_div(p, k);
    return n ? n : SEQ_PAGE;
}

void seq_tempo(seq_t *s)                 /* (0.57) a pattern with its own tempo: it plays at it; (1.3) the song's kept,
                                          * and back with the first pattern without (until 1.2 it stayed) */
{
    if (s->pat.flags & SEQ_PAT_TEMPO) {
        if (!s->tempo_own)
            s->song_bpm = s->bpm;
        s->tempo_own = 1;
        s->bpm = s->pat.bpm;
    } else if (s->tempo_own) {
        s->tempo_own = 0;
        s->bpm = s->song_bpm;
    }
}

void seq_speeds(seq_t *s, uint32_t was)
{
    for (uint32_t k = 0; k < SEQ_TRACKS; k++)
        if ((was ^ s->pat.speed) >> 2u * k & 3u)
            s->sub[k] = (uint8_t)(s->pat_steps % seq_track_div(&s->pat, k));
}

void seq_replace(seq_t *s, const seq_pattern_t *src)
{
    const uint32_t speed = s->pat.speed;
    if (src)
        memcpy(&s->pat, src, sizeof s->pat);
    else
        seq_defaults(&s->pat);
    /* Old bank slots have erased bytes beyond the saved record. */
    for (unsigned t = 0; t < SEQ_TRACKS; ++t)
        if (!sc_valid(&s->pat.sc[t])) s->pat.sc[t] = (sidechain_t)SC_DEFAULT;
    if (!seq_locks_valid(&s->pat)) {     /* (0.35: one saved before its locks: the flash erased past it, none; 0.62
                                          * nor its SPEED) */
        s->pat.nlocks = 0;
        s->pat.speed = 0;
    }
    seq_tempo(s);
    seq_speeds(s, speed);
}

void seq_load(seq_t *s, const seq_pattern_t *src)
{
    seq_replace(s, src);
    steps_reset(s);
}

/* a track's step: its notes start at at_q8 (one already sounding on the track is ended first), and end gate later;
 * (1.2) rep: a ratchet's repeat, its notes again, its locks as they are. A step with a note ends the repeats of the one
 * before it. (1.11) soft: a flam's first hit, half as hard */
static void play_step(seq_t *s, uint32_t track, uint32_t step, int32_t at_q8, int32_t gate, int rep, int soft,
                      seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    const seq_step_t *t = &s->pat.track[track].step[step];
    const uint8_t vel = soft ? (uint8_t)((t->vel + 1u) / 2u) : t->vel;
    if (soft)
        gate = SEQ_FLAM_Q8 - SEQ_FLAM_Q8 / 8;
    if (!rep && t->on)
        for (uint32_t i = 0; i < 2u; i++)
            if (s->pend[track][i].rep)
                s->pend[track][i].at_q8 = SEQ_FAR;
    if (!rep)
        put(ev, ne, max, at_q8, SEQ_EV_LOCK, (uint8_t)step, t->on, (uint8_t)track);   /* (0.35) its locks, or none:
                                                                              * the track's own knobs again; 0.62 a
                                                                              * step without a note: its own alone */
    if (!t->on)
        return;
    if (seq_arp_on(s, track)) {          /* (0.34) its arp's: held for the step's length (its notes flash the track) */
        seq_arp_t *a = &s->arp[track];
        for (uint32_t k = 0; k < t->n && k < SEQ_NOTES && a->in_n < SEQ_ARP_NOTES; k++) {
            a->in[a->in_n].note = t->note[k];
            a->in[a->in_n].vel = t->vel;
            a->in[a->in_n].at_q8 = at_q8;
            a->in[a->in_n].rel_q8 = at_q8 + gate;
            a->in_n++;
        }
        return;
    }
    s->hits[track]++;
    for (uint32_t k = 0; k < t->n && k < SEQ_NOTES; k++) {
        const uint8_t note = t->note[k];
        for (uint32_t i = 0; i < s->nsounding; i++)
            if (s->sounding[i].note == note && s->sounding[i].track == track) {   /* sounding: ended, anew */
                put(ev, ne, max, at_q8, SEQ_EV_OFF, note, 0, (uint8_t)track);
                s->sounding[i] = s->sounding[--s->nsounding];
                break;
            }
        if (s->nsounding >= SEQ_SOUNDING)
            continue;
        put(ev, ne, max, at_q8, SEQ_EV_ON, note, vel, (uint8_t)track);
        s->sounding[s->nsounding].note = note;
        s->sounding[s->nsounding].track = (uint8_t)track;
        s->sounding[s->nsounding].off_q8 = at_q8 + gate;
        s->nsounding++;
    }
}

/* the steps waiting (swung or moved later, the next one early, a ratchet's repeats) that come before limit_q8 */
static __attribute__((noinline)) void flush_due(seq_t *s, int32_t limit_q8, seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    for (uint32_t track = 0; track < SEQ_TRACKS; track++)
        for (;;) {
            seq_pend_t *d = &s->pend[track][s->pend[track][1].at_q8 < s->pend[track][0].at_q8];   /* (the sooner) */
            if (d->at_q8 >= limit_q8)
                break;
            const seq_pend_t now = *d;
            d->rep = 1;
            d->soft = 0;
            d->at_q8 = SEQ_FAR;
            if (s->mute & (1u << track))
                continue;
            if (now.rep) {               /* (a repeat where the next step begins: that step's, not its) */
                const seq_pend_t *o = &s->pend[track][d == &s->pend[track][0]];
                const int32_t near = now.at_q8 + (int32_t)(SEQ_GRID << 8);
                if (!o->rep && o->at_q8 < near)
                    continue;
                if (s->due_q8 != SEQ_FAR && s->due_q8 >= now.at_q8 && s->due_q8 < near) {
                    *d = now;            /* (on the 16th: after its steps, unless this track's ends it) */
                    d->at_q8 = s->due_q8 + 1;
                    continue;
                }
            }
            if (!now.rep && s->early[track] == now.step + 1u && s->skip[track] == now.step + 1u)
                continue;                /* (1.2: early, and recorded live meanwhile: heard already) */
            play_step(s, track, now.step, now.at_q8, now.gate_q8, now.rep, now.soft, ev, ne, max);
            if (now.left && s->pat.track[track].step[now.step].on) {
                d->left = (uint8_t)(now.left - 1u);
                d->at_q8 = now.at_q8 + now.gap_q8;
            }
        }
}
static inline __attribute__((always_inline)) void flush_pending(seq_t *s, int32_t limit_q8, seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    for (uint32_t track = 0; track < SEQ_TRACKS; track++)   /* (most blocks: none due) */
        if (s->pend[track][0].at_q8 < limit_q8 || s->pend[track][1].at_q8 < limit_q8) {
            PLAT_FAR(flush_due)(s, limit_q8, ev, ne, max);
            return;
        }
}

/* a track's step whose 16th (the pattern's own, pair) is at at_q8: as late as its swing puts it, moved by its MICRO,
 * but no sooner than from_q8, its ratchet's repeats over its length. Played now if that is when (from_q8), else when
 * its time comes */
static void step_put(seq_t *s, uint32_t track, uint32_t step, uint32_t pair, int32_t at_q8, int32_t from_q8, int32_t st,
                     seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    const seq_step_t *t = &s->pat.track[track].step[step];
    const uint32_t span = t->len * seq_track_div(&s->pat, track);   /* (its length in the song's 16ths) */
    const int32_t late = swing_q8(s, track, pair);
    uint32_t n;
    int32_t at = at_q8 + late + seq_lock_time(&s->pat, track, step, &n) * (st / 100);
    int soft = 0;
    if (seq_arp_on(s, track))            /* (an arp has its own repeats) */
        n = 1;
    if (n == SEQ_FLAM) {                 /* (1.11) its soft hit first; no time for one (the first step after PLAY): none */
        n = 1;
        if (t->on && at - SEQ_FLAM_Q8 >= from_q8) {
            soft = 1;
            at -= SEQ_FLAM_Q8;
        }
    }
    if (at < from_q8)
        at = from_q8;
    /* (0.63: no further than 32 bits hold. A long step of a slow track at a slow tempo, 48 steps at 1/2 and
     * 30 BPM, went past them: a length below nothing, the note's end put before its start, and the note never
     * ended, here or over MIDI) */
    const int64_t whole = (int64_t)span * st + swing_q8(s, track, pair + span) - late - (n > 1u ? 0 : st / 8);
    int32_t gate = whole > 0x70000000 ? 0x70000000 : (int32_t)whole, gap = 0;
    if (n > 1u) {
        gap = gate / (int32_t)n;
        gate = gap - gap / 8;
    }
    if (soft) {
        gap = SEQ_FLAM_Q8;
        n = 2;
    }
    seq_pend_t *d = &s->pend[track][0];
    if (at > from_q8) {                  /* later: when its time comes */
        if (d->at_q8 != SEQ_FAR && (d[1].at_q8 == SEQ_FAR || d[1].rep > d->rep))
            d++;                         /* (both taken: a ratchet's repeats go) */
        *d = (seq_pend_t){at, gate, gap, (uint8_t)step, (uint8_t)(n - 1u), 0, (uint8_t)soft};
        return;
    }
    play_step(s, track, step, at, gate, 0, soft, ev, ne, max);
    if (n > 1u && t->on) {               /* (its own repeats: those before it ended by it) */
        if (d->at_q8 != SEQ_FAR)
            d++;
        *d = (seq_pend_t){at + gap, gate, gap, (uint8_t)step, (uint8_t)(n - 2u), 1, 0};
    }
}

/* a step's condition met (0.62), in the round of its track it comes in */
static int step_met(seq_t *s, uint32_t track, uint32_t step, uint32_t round)
{
    const int cond = seq_lock_get(&s->pat, track, step, SEQ_LK_COND);
    if (cond <= 0)
        return 1;
    const uint32_t was = s->rounds[track];
    s->rounds[track] = round;
    const int met = seq_cond_pass(s, track, (uint32_t)cond);
    s->rounds[track] = was;
    return met;
}

/* (1.2) the tracks' next steps that MICRO (1.11: or a flam) puts before their 16th, which is a step (st) after at_q8:
 * seen to now, their condition too. Not over the pattern's end while another waits: its own first step is not known
 * yet, and plays on its beat at the soonest */
static void look_ahead(seq_t *s, int32_t at_q8, int32_t st, seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    const int over = s->pat_steps >= seq_length(&s->pat);
    if (over && (s->next != SEQ_NO_PATTERN || s->row_ready))   /* (1.5: or the song's next row) */
        return;
    const uint32_t pair = over ? 0u : s->pat_steps;
    for (uint32_t track = 0; track < SEQ_TRACKS; track++) {
        const seq_track_t *tr = &s->pat.track[track];
        if (s->sub[track])               /* (a slower track, between its steps) */
            continue;
        uint32_t step = (uint32_t)(s->step[track] + 1), round = s->rounds[track];
        if (step >= tr->length) {
            step = 0;
            round++;
        }
        uint32_t n = 1;
        const int32_t micro = tr->step[step].on ? seq_lock_time(&s->pat, track, step, &n) : 0;
        if ((micro >= 0 && n != SEQ_FLAM) ||
            swing_q8(s, track, pair) + micro * (st / 100) - (n == SEQ_FLAM ? SEQ_FLAM_Q8 : 0) >= 0)
            continue;
        s->early[track] = (uint8_t)(step + 1u);
        if (step_met(s, track, step, round))
            step_put(s, track, step, pair, at_q8 + st, at_q8, st, ev, ne, max);
    }
}

/* the next step of every track, at at_q8 (each round its own length): its notes start then, or (the second of a pair)
 * as late as the track's swing puts them, and end an eighth of a step before the end of their length's last step.
 * Counting in, only the beats */
static __attribute__((noinline)) void fire(seq_t *s, int32_t at_q8, seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    const uint32_t count = s->count++;
    int32_t st = straight_q8(s);
    if (s->count_in) {                   /* a count-in: a beat on each quarter note, the tracks waiting */
        if (count % 4u == 0u)
            put(ev, ne, max, at_q8, SEQ_EV_BEAT, count % 16u == 0u, 0, 0);
        if (--s->count_in == 0u) {
            s->count = 0;                /* (the first step next: on the beat, unswung) */
            s->start_due = 1;
        }
        return;
    }
    if (s->start_due) {                  /* the count-in over: MIDI start with the first step */
        s->start_due = 0;
        put(ev, ne, max, at_q8, SEQ_EV_START, 0, 0, 0);
    }
    if (!s->ticking)                     /* (0.34) the song's ticks from its first step: the arps on them */
        for (uint32_t k = 0; k < SEQ_S_TRACKS; k++)
            s->arp[k].free_q8 = SEQ_FAR;
    s->ticking = 1;
    s->tick_no = count * SEQ_CLOCKS_PER_STEP;   /* (the clock in's: a tick each, seq_midi_clock) */
    s->tick_q8 = at_q8;
    s->tick_left = s->ext ? 0u : (uint8_t)SEQ_CLOCKS_PER_STEP;
    const int over = s->pat_steps >= seq_length(&s->pat);
    const int row = s->row_ready && (over || s->fresh);   /* (1.5) the song's row, at a start too */
    s->fresh = 0;
    if (over) {
        s->pat_steps = 0;
        s->turns++;
    }
    if (over || row) {                   /* the pattern's end: the next one in, if it is ready */
        const int in = s->next_ready && s->next != SEQ_NO_PATTERN && s->edits == s->saved;
        if (row && (in || s->next == SEQ_NO_PATTERN)) {
            const uint8_t is = s->row_ready;
            s->row_ready = SEQ_ROW_NONE;
            if (is == SEQ_ROW_STOP) {    /* the song is over: nothing of this step (the next block stops) */
                s->want = SEQ_WANT_STOP;
                s->tick_left = 0;
                return;
            }
            s->mute = s->row_mute;
        }
        if (in) {
            const uint32_t sample = (uint32_t)(at_q8 < 0 ? 0 : at_q8) >> 8;
            s->change_at = (uint16_t)(sample / SEQ_GRID * SEQ_GRID);
            seq_load(s, s->next_src);
            for (uint32_t k = 0; k < SEQ_S_TRACKS && s->next_arps; k++) {   /* (1.3: other sounds with it: its first
                                          * step to their arps) */
                s->arp[k].mode = s->next_arp[k].mode;
                s->arp[k].rate = s->next_arp[k].rate;
                s->arp[k].octaves = s->next_arp[k].octaves;
                s->arp[k].gate = s->next_arp[k].gate;
                s->arp[k].hold = s->next_arp[k].hold;
            }
            s->next_arps = 0;
            s->pattern = s->next;
            s->next = SEQ_NO_PATTERN;
            s->next_ready = 0;
            st = straight_q8(s);         /* (0.63: its own tempo's step, if it has one: its first step's notes
                                          * were as long as the old tempo's) */
        }
    }
    s->pat_steps++;
    if (s->beats && count % 4u == 0u)    /* a quarter note: the metronome's click (the bar's first: its accent) */
        put(ev, ne, max, at_q8, SEQ_EV_BEAT, count % 16u == 0u, 0, 0);
    for (uint32_t track = 0; track < SEQ_TRACKS; track++) {
        const seq_track_t *tr = &s->pat.track[track];
        const uint32_t length = tr->length ? tr->length : 1u;
        const uint32_t div = seq_track_div(&s->pat, track);
        if (div > 1u) {                  /* (0.62) a slower track: a step every div of the song's 16ths */
            const uint32_t ph = s->sub[track];
            s->sub[track] = (uint8_t)((ph + 1u) % div);
            if (ph)
                continue;
        }
        int32_t step = s->step[track] + 1;
        if (step < 0 || (uint32_t)step >= length) {
            if (s->step[track] >= 0)     /* (0.62) a round of it over */
                s->rounds[track]++;
            step = 0;
        }
        s->step[track] = step;
        const seq_step_t *t = &tr->step[step];
        if (s->skip[track]) {            /* a note recorded live just ahead of this step: heard already, once */
            const int here = s->skip[track] == (uint8_t)(step + 1);
            s->skip[track] = 0;
            if (here) {
                s->early[track] = 0;
                continue;
            }
        }
        if (s->early[track]) {           /* (1.2) seen to already, early; not played yet (the clock in's came
                                          * sooner than it promised): now */
            const int here = s->early[track] == (uint8_t)(step + 1);
            s->early[track] = 0;
            if (here) {
                for (uint32_t i = 0; i < 2u; i++)
                    if (s->pend[track][i].at_q8 != SEQ_FAR && s->pend[track][i].at_q8 > at_q8 && !s->pend[track][i].rep &&
                        s->pend[track][i].step == (uint32_t)step)
                        s->pend[track][i].at_q8 = at_q8;
                continue;
            }
        }
        if ((!t->on && !seq_lock_mask(&s->pat, track, (uint32_t)step, 0)) || (s->mute & (1u << track)))
            continue;                    /* (muted: no note; 0.35: a step off with locks: its locks alone) */
        if (!step_met(s, track, (uint32_t)step, s->rounds[track]))
            continue;                    /* (0.62) its condition not met: neither its note nor its locks */
        /* (0.63) the pair by the pattern's own 16ths, not the song's since PLAY: the same while every pattern
         * played is an even number of them long; after one of an odd length the swing was the other way round, the
         * first of each pair late, in every pattern after it (and in its own every second time round) */
        step_put(s, track, (uint32_t)step, s->pat_steps - 1u, at_q8, at_q8, st, ev, ne, max);
    }
    look_ahead(s, at_q8, st, ev, ne, max);
}

static __attribute__((noinline)) void start(seq_t *s, int ext, seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    s->playing = 1;
    s->ticking = 0;
    s->tick_left = 0;
    s->ext_ticks_n = 0;
    steps_reset(s);
    s->count = 0;
    s->fresh = 1;
    if (ext) {                           /* the first step on the next clock in */
        s->ext_ticks = 0;
        s->due_q8 = SEQ_FAR;
    } else {
        s->due_q8 = s->clock_q8 = s->start_q8;   /* (1.6: Link's start, inside the block) */
        if (!s->count_in)                /* (counting in: MIDI start with the first step) */
            put(ev, ne, max, s->start_q8, SEQ_EV_START, 0, 0, 0);
    }
    s->start_q8 = 0;
}

static __attribute__((noinline)) void stop(seq_t *s, seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    all_off(s, ev, ne, max);
    if (!s->ext)
        put(ev, ne, max, 0, SEQ_EV_STOP, 0, 0, 0);
    s->playing = 0;
    s->fresh = 0;
    s->count_in = 0;
    s->start_due = 0;
    steps_reset(s);
    s->due_q8 = SEQ_FAR;
    s->ticking = 0;                      /* (0.34: the arps on their own ticks again, from the next block) */
    s->tick_left = 0;
    s->ext_ticks_n = 0;
}

/* a clock in: ours until now, its tempo is taken to be ours; (1.16) its first beat measured from its next tick on */
static void ext_in(seq_t *s)
{
    if (!s->ext)
        s->ext_step_q8 = straight_q8(s);
    s->ext = 1;
    s->ext_quiet = 0;
    s->win_ticks = UINT32_MAX;
}

void seq_midi_clock(seq_t *s)
{
    if (!s->ext) {                       /* a clock in again: its tempo from this beat on */
        ext_in(s);
        if (s->playing) {                /* playing on our own clock: from here on the clock in's */
            s->ext_ticks = 0;
            s->due_q8 = SEQ_FAR;
        }
    }
    s->ext_quiet = 0;
    if (++s->win_ticks == 0)             /* (1.16) the first tick begins the beat (counted as one, 120 read as 122) */
        s->win_samples = 0;
    else if (s->win_ticks == 24u) {      /* a beat (4 steps): the tempo, smoothed */
        const int32_t by = (int32_t)(s->win_samples * 64u) - s->ext_step_q8;   /* x 256 / 4 */
        /* (1.0) the clocks are seen a block at a time, so a steady tempo measures up to ~1 % off, beat by beat: under
         * 1/32 off, an eighth of the way (it stays put: the tempo shown, ECHO's time); a real change, half */
        s->ext_step_q8 += by / (by < s->ext_step_q8 / 32 && -by < s->ext_step_q8 / 32 ? 8 : 2);
        s->win_samples = s->win_ticks = 0;
    }
    if (s->playing) {
        if (s->ext_ticks % SEQ_CLOCKS_PER_STEP == 0)   /* a step: on the tick (its tracks' swing delays their notes) */
            s->due_q8 = 0;
        if (s->ext_ticks_n < 4u)         /* (0.34) a tick for the arps, at the next block's start */
            s->ext_tick[s->ext_ticks_n++] = s->ext_ticks;
        s->ext_ticks++;
    }
}

void seq_midi_start(seq_t *s, int cont)
{
    /* at once, not at the next block: the first clock may come in with it (the first step on it). (1.16) A stop come just
     * before it, in the same block, is done here (a master that jumps while it plays sends the two together: the block
     * stopped the run just begun); its tempo is measured afresh (the silence since the stop was taken for a slow beat) */
    const int anew = !cont || !s->playing || s->want == SEQ_WANT_STOP;
    s->want = SEQ_WANT_NONE;
    s->all_off = 1;
    ext_in(s);
    s->count_in = 0;                     /* (the clock in's start: no count-in) */
    s->start_due = 0;
    s->playing = 1;
    if (anew) {                          /* (1.16: CONTINUE from a stop too: the song's row in with it) */
        steps_reset(s);
        s->count = 0;
        s->fresh = 1;
    }
    s->ext_ticks = 0;
    s->due_q8 = SEQ_FAR;
    s->ticking = 0;
    s->tick_left = 0;
    s->ext_ticks_n = 0;
}

/* ------------------------------------------------------------------ the arpeggiator (0.34) --- */
static int arp_find(const seq_arp_t *a, uint8_t note)
{
    for (uint32_t i = 0; i < a->n; i++)
        if (a->note[i] == note)
            return (int)i;
    return -1;
}

static void arp_remove(seq_arp_t *a, uint32_t i)   /* (the others kept in the order they came) */
{
    for (; i + 1u < a->n; i++) {
        a->note[i] = a->note[i + 1u];
        a->vel[i] = a->vel[i + 1u];
        a->rel_q8[i] = a->rel_q8[i + 1u];
    }
    a->n--;
    if (!a->n)                           /* (all let go: the next ones from its order's start) */
        a->pos = 0;
}

/* a note held: a key's (rel_q8 SEQ_FAR) until let go (HOLD: ARP_KEPT then), a step's until rel_q8; held already, its velocity anew and the
 * later let-go; full, the oldest goes */
static void arp_add(seq_arp_t *a, uint8_t note, uint8_t vel, int32_t rel_q8)
{
    const int i = arp_find(a, note);
    if (i >= 0) {
        a->vel[i] = vel;
        if (rel_q8 == SEQ_FAR || (a->rel_q8[i] != SEQ_FAR && rel_q8 > a->rel_q8[i]))
            a->rel_q8[i] = rel_q8;
        return;
    }
    if (a->n >= SEQ_ARP_NOTES)
        arp_remove(a, 0);
    a->note[a->n] = note;
    a->vel[a->n] = vel;
    a->rel_q8[a->n] = rel_q8;
    a->n++;
}

static void arp_kept_go(seq_arp_t *a)        /* the notes HOLD kept, gone */
{
    for (uint32_t i = 0; i < a->n;)
        if (a->rel_q8[i] == ARP_KEPT)
            arp_remove(a, i);
        else
            i++;
    a->latched = 0;
}

int seq_sounds(const seq_t *s, uint32_t track, uint8_t note)
{
    for (uint32_t i = 0; i < s->nsounding; i++)
        if (s->sounding[i].note == note && s->sounding[i].track == track)
            return 1;
    return 0;
}

int seq_arp_note(seq_t *s, uint32_t track, uint8_t note, uint8_t vel)
{
    if (!seq_arp_on(s, track))
        return 0;
    seq_arp_t *a = &s->arp[track];
    if (vel) {
        if (a->latched)                  /* HOLD: keys again after all were let go: the notes kept go */
            arp_kept_go(a);
        arp_add(a, note, vel, SEQ_FAR);
        return 1;
    }
    const int i = arp_find(a, note);
    if (i < 0 || a->rel_q8[i] != SEQ_FAR)  /* not a key's: a step's, let go by its step; none: the synth's own */
        return i >= 0;
    if (a->hold) {                       /* HOLD: kept; once every key is let go, until the next */
        a->rel_q8[i] = ARP_KEPT;
        a->latched = 1;
        for (uint32_t k = 0; k < a->n; k++)
            if (a->rel_q8[k] == SEQ_FAR)
                a->latched = 0;
    } else
        arp_remove(a, (uint32_t)i);
    return 1;
}

/* its order: the notes held, low to high (AS PLAYED: as they came), then each an octave up, as many octaves as it
 * has; DOWN the other way; UP-DOWN up and back, the ends once */
uint32_t seq_arp_order(const seq_arp_t *a, uint8_t *out)
{
    uint8_t notes[SEQ_ARP_NOTES];
    const uint32_t n = a->n, octaves = a->octaves < 1u ? 1u : a->octaves > 4u ? 4u : a->octaves;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t v = a->note[i];
        uint32_t j = i;
        if (a->mode != SEQ_ARP_PLAYED)   /* (sorted, as it goes) */
            for (; j > 0 && notes[j - 1u] > v; j--)
                notes[j] = notes[j - 1u];
        notes[j] = v;
    }
    uint32_t len = 0;
    for (uint32_t o = 0; o < octaves; o++)
        for (uint32_t i = 0; i < n; i++)
            out[len++] = (uint8_t)(notes[i] + 12u * o > 127u ? 127u : notes[i] + 12u * o);
    if (a->mode == SEQ_ARP_DOWN)
        for (uint32_t i = 0; i < len / 2u; i++) {
            const uint8_t t = out[i];
            out[i] = out[len - 1u - i];
            out[len - 1u - i] = t;
        }
    else if (a->mode == SEQ_ARP_UPDOWN && len > 2u) {
        const uint32_t up = len;
        for (uint32_t i = up - 2u; i >= 1u; i--)
            out[len++] = out[i];
    }
    return len;
}

static uint8_t arp_vel(const seq_arp_t *a, uint8_t note)   /* the velocity of the held note it comes from */
{
    for (uint32_t i = 0; i < a->n; i++)
        if (note >= a->note[i] && (note - a->note[i]) % 12u == 0u)
            return a->vel[i];
    return a->n ? a->vel[a->n - 1u] : 100u;
}

/* a note of its: one sounding on the track ended first; its end len_q8 later */
static void arp_play(seq_t *s, uint32_t track, uint8_t note, uint8_t vel, int32_t at_q8, int32_t len_q8,
                     seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    for (uint32_t i = 0; i < s->nsounding; i++)
        if (s->sounding[i].note == note && s->sounding[i].track == track) {   /* (its end, or now if that is later) */
            put(ev, ne, max, s->sounding[i].off_q8 < at_q8 ? s->sounding[i].off_q8 : at_q8, SEQ_EV_OFF, note, 0,
                (uint8_t)track);
            s->sounding[i] = s->sounding[--s->nsounding];
            break;
        }
    if (s->nsounding >= SEQ_SOUNDING)
        return;
    put(ev, ne, max, at_q8, SEQ_EV_ON, note, vel, (uint8_t)track);
    s->sounding[s->nsounding].note = note;
    s->sounding[s->nsounding].track = (uint8_t)track;
    s->sounding[s->nsounding].off_q8 = at_q8 + (len_q8 > (int32_t)(SEQ_GRID << 8) ? len_q8 : (int32_t)(SEQ_GRID << 8));
    s->nsounding++;
    s->arp[track].last = note;
}

/* a tick of the song (or its own), number no: every rate ticks, its next note (CHORD: all its notes, an octave up
 * each time round) */
static void arp_tick(seq_t *s, uint32_t track, uint32_t no, int32_t at_q8, int32_t tick_q8, seq_event_t *ev,
                     uint32_t *ne, uint32_t max)
{
    seq_arp_t *a = &s->arp[track];
    const uint32_t rate = a->rate ? a->rate : SEQ_CLOCKS_PER_STEP;
    if (!a->n || no % rate || (s->mute & (1u << track)))
        return;
    /* (in 32 bits: a 64-bit multiply beside a load is the FM-1 core's erratum, felucca-bsp docs/CPU.md; rate x tick_q8
     * is under 46 M at 30 BPM, a hundredth of it times GATE too) */
    const int32_t len = (int32_t)rate * tick_q8 / 100 * (int32_t)(a->gate ? a->gate : 50u);
    if (a->mode == SEQ_ARP_CHORD) {
        const uint32_t octaves = a->octaves < 1u ? 1u : a->octaves > 4u ? 4u : a->octaves, o = a->pos % octaves;
        a->pos = (uint8_t)((o + 1u) % octaves);
        for (uint32_t i = 0; i < a->n; i++)
            arp_play(s, track, (uint8_t)(a->note[i] + 12u * o > 127u ? 127u : a->note[i] + 12u * o), a->vel[i], at_q8,
                     len, ev, ne, max);
    } else {
        uint8_t order[SEQ_ARP_ORDER];
        const uint32_t n = seq_arp_order(a, order);
        uint32_t i;
        if (a->mode == SEQ_ARP_RANDOM) {   /* (not the same twice running, while there is another) */
            a->rnd = a->rnd * 1664525u + 1013904223u;
            i = (a->rnd >> 16) % n;
            if (n > 1u && order[i] == a->last)
                i = (i + 1u) % n;
        } else {
            i = a->pos % n;
            a->pos = (uint8_t)((i + 1u) % n);
        }
        arp_play(s, track, order[i], arp_vel(a, order[i]), at_q8, len, ev, ne, max);
    }
    a->played++;
    s->hits[track]++;
}

/* the song's ticks of the step playing that come before limit_q8 (6 a step, from its start), at most 16 a block */
static inline __attribute__((always_inline)) void song_ticks(seq_t *s, int32_t limit_q8, int32_t *tk_at, uint32_t *tk_no, uint32_t *ntk)
{
    const int32_t tick = straight_q8(s) / (int32_t)SEQ_CLOCKS_PER_STEP;
    while (s->tick_left && s->tick_q8 < limit_q8 && *ntk < 16u) {
        tk_at[*ntk] = s->tick_q8;
        tk_no[(*ntk)++] = s->tick_no++;
        s->tick_q8 += tick;
        s->tick_left--;
    }
}

/* each arp's block: its steps' notes held and let go, its ticks (the song's, tk: at and number; stopped, its own), in
 * the order they fall (at the same time: let go, held, then the tick) */
static __attribute__((noinline)) void arps_block(seq_t *s, int32_t span, const int32_t *tk_at, const uint32_t *tk_no, uint32_t ntk,
                       seq_event_t *ev, uint32_t *ne, uint32_t max)
{
    const int32_t tick_q8 = straight_q8(s) / (int32_t)SEQ_CLOCKS_PER_STEP;
    for (uint32_t track = 0; track < SEQ_S_TRACKS; track++) {
        seq_arp_t *a = &s->arp[track];
        const int on = seq_arp_on(s, track);
        if (!on) {                       /* off (or turned off): nothing held, its notes ended */
            if (a->was & 1u) {
                for (uint32_t i = 0; i < s->nsounding;)
                    if (s->sounding[i].track == track) {
                        put(ev, ne, max, 0, SEQ_EV_OFF, s->sounding[i].note, 0, (uint8_t)track);
                        s->sounding[i] = s->sounding[--s->nsounding];
                    } else
                        i++;
            }
            a->n = a->latched = a->pos = 0;
            a->in_n = 0;
            a->free_q8 = SEQ_FAR;
            a->was = 0;
            continue;
        }
        if ((a->was & 2u) && !a->hold)   /* HOLD off: the notes kept go (1.6.1: other keys still down too) */
            arp_kept_go(a);
        a->was = (uint8_t)(1u | (a->hold ? 2u : 0u));
        if (!s->ticking && a->n && a->free_q8 == SEQ_FAR) {   /* stopped, a first note: its own ticks, from now */
            a->free_q8 = 0;
            a->free_ticks = 0;
        }
        uint32_t ki = 0, ii = 0;
        for (;;) {
            int32_t t_tick = SEQ_FAR, t_in = ii < a->in_n ? a->in[ii].at_q8 : SEQ_FAR, t_rel = SEQ_FAR;
            if (s->ticking)
                t_tick = ki < ntk ? tk_at[ki] : SEQ_FAR;
            else                         /* (1.16: with nothing held too, or its clock went on behind the block, and the
                                          * next key played every note of the pause at once) */
                t_tick = a->free_q8;
            for (uint32_t i = 0; i < a->n; i++)
                if (a->rel_q8[i] < t_rel)
                    t_rel = a->rel_q8[i];
            const int32_t t = t_rel < t_in ? (t_rel < t_tick ? t_rel : t_tick) : (t_in < t_tick ? t_in : t_tick);
            if (t >= span)
                break;
            if (t_rel == t) {            /* a step's notes let go */
                for (uint32_t i = 0; i < a->n;)
                    if (a->rel_q8[i] <= t)
                        arp_remove(a, i);
                    else
                        i++;
            } else if (t_in == t) {      /* a step's notes held */
                if (!s->ticking && !a->n && a->free_q8 == SEQ_FAR) {
                    a->free_q8 = t;
                    a->free_ticks = 0;
                }
                arp_add(a, a->in[ii].note, a->in[ii].vel, a->in[ii].rel_q8);
                ii++;
            } else if (s->ticking) {     /* the song's tick */
                arp_tick(s, track, tk_no[ki], t, tick_q8, ev, ne, max);
                ki++;
            } else {                     /* its own tick: stopped once nothing is held */
                if (!a->n) {
                    a->free_q8 = SEQ_FAR;
                    continue;
                }
                arp_tick(s, track, a->free_ticks++, t, tick_q8, ev, ne, max);
                a->free_q8 += tick_q8;
            }
        }
        a->in_n = 0;
        for (uint32_t i = 0; i < a->n; i++)
            if (a->rel_q8[i] < ARP_KEPT)
                a->rel_q8[i] -= span;
        if (a->free_q8 != SEQ_FAR)
            a->free_q8 -= span;
    }
}

static inline __attribute__((always_inline)) void sort(seq_event_t *ev, uint32_t ne)
{
    for (uint32_t i = 1; i < ne; i++) {
        seq_event_t e = ev[i];
        uint32_t j = i;
        while (j > 0 && (ev[j - 1].at > e.at || (ev[j - 1].at == e.at && ev[j - 1].type > e.type))) {
            ev[j] = ev[j - 1];
            j--;
        }
        ev[j] = e;
    }
}

PLAT_RAM_CODE uint32_t seq_block(seq_t *s, uint32_t n, seq_event_t *ev, uint32_t max)
{
    const int32_t span = (int32_t)(n << 8);
    s->change_at = UINT16_MAX;
    uint32_t ne = 0;
    const uint8_t want = s->want;
    if (s->all_off) {                    /* (MIDI start: what was sounding ends) */
        s->all_off = 0;
        PLAT_FAR(all_off)(s, ev, &ne, max);
    }
    if (s->mute)                         /* (0.26) a track muted: its notes sounding end now */
        for (uint32_t i = 0; i < s->nsounding;) {
            if (s->mute & (1u << s->sounding[i].track)) {
                put(ev, &ne, max, 0, SEQ_EV_OFF, s->sounding[i].note, 0, s->sounding[i].track);
                s->sounding[i] = s->sounding[--s->nsounding];
            } else
                i++;
        }
    if (want) {
        s->want = SEQ_WANT_NONE;
        if (want == SEQ_WANT_STOP) {
            if (s->playing)
                PLAT_FAR(stop)(s, ev, &ne, max);
        } else if (!s->playing) {
            PLAT_FAR(start)(s, s->ext, ev, &ne, max);
        }
    }
    if (s->ext) {
        s->ext_quiet += n;
        s->win_samples += n;
        if (s->ext_quiet > SEQ_EXT_TIMEOUT) {   /* the clock in stopped: on our own tempo, from the next step */
            s->ext = 0;
            if (s->playing && s->due_q8 == SEQ_FAR) {
                s->due_q8 = straight_q8(s);
                s->clock_q8 = 0;
            }
        }
    }
    int32_t tk_at[16];                   /* (0.34) the song's ticks in this block, for the arps */
    uint32_t tk_no[16], ntk = 0;
    if (s->playing) {
        while (s->due_q8 < span) {
            const int32_t at = s->due_q8;
            song_ticks(s, at, tk_at, tk_no, &ntk);   /* (the step before's) */
            flush_pending(s, at + 1, ev, &ne, max);   /* (a swung step comes before the next) */
            PLAT_FAR(fire)(s, at, ev, &ne, max);
            if (s->ext) {
                s->due_q8 = SEQ_FAR;     /* the next on its clock in */
                break;
            }
            s->due_q8 = at + straight_q8(s);
        }
        flush_pending(s, span, ev, &ne, max);   /* the waiting steps due in this block; the others nearer */
        for (uint32_t track = 0; track < SEQ_TRACKS; track++)
            for (uint32_t i = 0; i < 2u; i++)
                if (s->pend[track][i].at_q8 != SEQ_FAR)
                    s->pend[track][i].at_q8 -= span;
        song_ticks(s, span, tk_at, tk_no, &ntk);
        if (s->tick_left)
            s->tick_q8 -= span;
        if (s->ext && s->ticking)        /* (the clock in's ticks, at the block's start) */
            for (uint32_t i = 0; i < s->ext_ticks_n && ntk < 16u; i++) {
                for (uint32_t j = ntk++; j > 0; j--) {   /* (before the others: at 0) */
                    tk_at[j] = tk_at[j - 1u];
                    tk_no[j] = tk_no[j - 1u];
                }
                tk_at[0] = 0;
                tk_no[0] = s->ext_tick[s->ext_ticks_n - 1u - i];
            }
        s->ext_ticks_n = 0;
        if (!s->ext) {
            const int32_t tick = straight_q8(s) / (int32_t)SEQ_CLOCKS_PER_STEP;
            while (s->clock_q8 < span) {
                put(ev, &ne, max, s->clock_q8 > 0 ? s->clock_q8 : 0, SEQ_EV_CLOCK, 0, 0, 0);
                s->clock_q8 += tick;
            }
            s->clock_q8 -= span;
        }
        if (s->due_q8 != SEQ_FAR)
            s->due_q8 -= span;
    }
    for (uint32_t k = 0; k < SEQ_S_TRACKS; k++)   /* (most: every arp off, and seen to) */
        if (s->arp[k].mode || s->arp[k].was || s->arp[k].in_n || s->arp[k].n || s->arp[k].latched || s->arp[k].pos || s->arp[k].free_q8 != SEQ_FAR) {
            PLAT_FAR(arps_block)(s, span, tk_at, tk_no, ntk, ev, &ne, max);
            break;
        }   /* (0.34) */
    for (uint32_t i = 0; i < s->nsounding;) {   /* the notes that end in this block (stopped: the arps') */
        if (s->sounding[i].off_q8 < span) {
            put(ev, &ne, max, s->sounding[i].off_q8, SEQ_EV_OFF, s->sounding[i].note, 0, s->sounding[i].track);
            s->sounding[i] = s->sounding[--s->nsounding];
        } else {
            s->sounding[i].off_q8 -= span;
            i++;
        }
    }
    sort(ev, ne);
    return ne;
}
