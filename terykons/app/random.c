/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* RANDOM (1.2, ARP's third page): the selected track's steps varied by chance, from as they were. EUCLID (1.11, its
 * fourth): its rhythm, so many hits spread evenly over so many steps.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* K1 NOTES, a step takes the notes of another of the track's, or moves an octave (a drum's HITS: soft hits on its
 * empty steps); K2 VELOCITY, each up or down; K3 SOUND, each step's TIMBRE, MORPH and CUTOFF (a drum's TONE and DECAY)
 * locked away from where they were; K4 ROLL, another throw of the same dice (the one before to the left). Each from
 * the pattern as it was kept at the first turn: at 0 the track is as it was, and HOME + SEQ undoes the whole. The
 * amounts begin at 0 again once anything else changes the pattern, on another track and on another pattern */
enum { VARY_RANDOM = 1, VARY_EUCLID };
enum { EU_HITS, EU_STEPS, EU_ROTATE, EU_ACCENT };
static struct {
    uint32_t edits;                          /* the pattern's count after its last change: another since, a new start */
    uint8_t on, track, pattern;              /* (1.11: on, whose of the two pages) */
    uint8_t amount[3];
    uint8_t roll;                            /* 1..99 */
    uint8_t eu[4];                           /* EUCLID's knobs */
} rnd = {.roll = 1};

static int vary_on(uint32_t what)            /* a page's amounts still hold */
{
    return rnd.on == what && rnd.track == track_sel && rnd.pattern == seq.pattern && rnd.edits == seq.edits &&
           undo_of == (int8_t)seq.pattern;
}

static int random_on(void) { return vary_on(VARY_RANDOM); }

static uint32_t euclid_steps0(void) { return TRK.length < SEQ_PAGE ? TRK.length : SEQ_PAGE; }

/* a knob of the page turned: it goes on, or begins from the pattern as it is now, kept for UNDO; 0: not now, said */
static int vary_begin(uint32_t what)
{
    if (demo_writing || !undo_room()) {      /* (undo_pat a demo's on its way into the flash: a moment) */
        app_say(PAGE_NAME[active_page], demo_writing ? "WAIT: A DEMO" : "NO MEMORY");
        return 0;
    }
    if (vary_on(what))
        return 1;
    uint32_t f = plat_lock();
    undo_keep();
    rnd.pattern = seq.pattern;
    rnd.edits = seq.edits;
    plat_unlock(f);
    memset(rnd.amount, 0, sizeof rnd.amount);
    memset(rnd.eu, 0, sizeof rnd.eu);
    rnd.eu[EU_STEPS] = (uint8_t)euclid_steps0();
    rnd.on = (uint8_t)what;
    rnd.track = (uint8_t)track_sel;
    return 1;
}

/* the track from as it was kept, first: the pattern is unsaved then, so no other comes in between. 1: LOCKS FULL; -1
 * (1.16): another has come in since vary_begin looked: it is left alone */
static int vary_put(uint32_t t)
{
    int full = -1;
    const uint32_t f = plat_lock();
    if (rnd.pattern == seq.pattern) {
        full = seq_track_put(&seq.pat, t, &undo_pat, t) != 0;
        seq.edits++;
        undo_done = undo_sound = 0;
    }
    plat_unlock(f);
    return full;
}

static uint32_t random_amount(uint32_t i) { return random_on() ? rnd.amount[i % 3u] : 0u; }

static const char *random_name(uint32_t i)
{
    static const char *const NAME[4] = {"NOTES", "VELOCITY", "SOUND", "ROLL"};
    return i == 0u && SYNTH_IS_DRUM(track_sel) ? "HITS" : NAME[i & 3u];
}

static uint32_t random_of(uint32_t step, uint32_t what)   /* the throw's number for a step and what of it is asked */
{
    uint32_t x = (uint32_t)rnd.roll * 0x9E3779B1u ^ (step * 16u + what + 1u + rnd.track * 4096u) * 0x85EBCA77u;
    x = (x ^ x >> 15) * 0x2C1B3C6Du;
    x = (x ^ x >> 12) * 0x297A2D39u;
    return x ^ x >> 15;
}

static int32_t random_by(uint32_t step, uint32_t what, uint32_t amount, int32_t most)   /* up to most either way */
{
    return ((int32_t)(random_of(step, what) % 201u) - 100) * (int32_t)amount * most / 10000;
}

static void random_notes(uint32_t i, seq_step_t *st, const seq_track_t *src, const uint8_t *on, uint32_t n)
{
    const seq_step_t *o = &src->step[on[random_of(i, 1) % n]];
    const uint32_t r = random_of(i, 2);
    const int same = o->n == st->n && !memcmp(o->note, st->note, st->n);
    st->n = o->n;
    memcpy(st->note, o->note, sizeof st->note);
    if (same ? r & 1u : r % 5u == 0u) {      /* an octave: up from under C3, down from above C5, else either */
        const int32_t by = st->note[0] < 48u || (st->note[0] <= 72u && (r & 64u)) ? 12 : -12;
        for (uint32_t k = 0; k < st->n; k++)
            st->note[k] = (uint8_t)clamp((int32_t)st->note[k] + by, 0, 127);
    }
}

static void random_apply(void)               /* the track from as it was kept, by the amounts and the throw */
{
    static const uint8_t KNOB[2][3] = {{SEQ_LK_OSC0, SEQ_LK_OSC1, SEQ_LK_CUTOFF}, {SEQ_LK_OSC0, SEQ_LK_OSC1}};
    const uint32_t t = rnd.track, drum = SYNTH_IS_DRUM(t), len = undo_pat.track[t].length;
    const seq_track_t *src = &undo_pat.track[t];
    uint8_t on[SEQ_STEPS];
    uint32_t n = 0;
    for (uint32_t i = 0; i < len; i++)
        if (src->step[i].on)
            on[n++] = (uint8_t)i;
    int full = vary_put(t);
    if (full < 0)
        return;
    for (uint32_t i = 0; i < len; i++) {     /* (a step at a time: the interrupts held off a moment each) */
        seq_step_t st = src->step[i];
        const uint32_t own = seq_lock_mask(&undo_pat, t, i, 0);
        if (!st.on) {                        /* (a step's locks alone: as it is) */
            if (!drum || own || random_of(i, 0) % 250u >= rnd.amount[0])
                continue;
            st.on = st.n = st.len = 1;
            for (uint32_t k = 0; k < SEQ_NOTES; k++)
                st.note[k] = DRUM_NOTE[t - SYNTH_S_TRACKS];
            st.vel = (uint8_t)(25u + random_of(i, 1) % 45u);
        } else if (!drum && random_of(i, 0) % 100u < rnd.amount[0])
            random_notes(i, &st, src, on, n);
        st.vel = (uint8_t)clamp((int32_t)st.vel + random_by(i, 3, rnd.amount[1], 64), 1, 127);
        const uint32_t f = plat_lock();
        seq.pat.track[t].step[i] = st;
        if (rnd.amount[2] && !(own >> SEQ_LK_SOUND & 1u))   /* (a step with a sound of its own: that one's) */
            for (uint32_t k = 0; k < 3u - drum; k++) {
                const uint32_t p = KNOB[drum][k];
                int v = seq_lock_get(&undo_pat, t, i, p);
                if (v < 0)
                    v = seq_lock_get(&undo_pat, t, SEQ_STEP_ALL, p);
                if (v < 0)
                    v = own_of(t, p, 0);
                full |= seq_lock_set(&seq.pat, t, i, p, clamp(v + random_by(i, 4u + k, rnd.amount[2], 50), 0, 100)) != 0;
            }
        plat_unlock(f);
    }
    rnd.edits = seq.edits;
    if (full)
        app_say("LOCKS", "FULL");
}

static void random_turn(uint32_t index, int32_t e)
{
    char b[8];
    uint32_t any_on = SYNTH_IS_DRUM(track_sel);   /* (a drum's empty steps take hits) */
    for (uint32_t i = 0; i < TRK.length; i++)
        any_on |= TRK.step[i].on;
    if (!any_on) {                           /* nothing to vary: nothing changed, nothing kept */
        app_say(TRACK_NAME[track_sel], "NO STEPS YET");
        return;
    }
    if (!vary_begin(VARY_RANDOM))
        return;
    const int any = rnd.amount[0] || rnd.amount[1] || rnd.amount[2];
    if (index == 3u) {
        rnd.roll = (uint8_t)clamp((int32_t)rnd.roll + e, 1, 99);
        int_text(rnd.roll, b);
    } else {
        rnd.amount[index] = (uint8_t)clamp((int32_t)rnd.amount[index] + e, 0, 100);
        int_text(rnd.amount[index], b);
        text_cat(b, "%");
    }
    app_say(random_name(index), b);
    if (any || (index < 3u && rnd.amount[index]))   /* (nothing asked yet: nothing changed) */
        random_apply();
}

/* EUCLID: K1 HITS, how many (0: the track as it was), K2 STEPS, over how many, again and again to the track's end, K3
 * ROTATE, all of them so many steps later, K4 ACCENT, the hits after each round's first softer. Ordinary steps: a hit
 * on a step that was on keeps its locks, a step that falls silent loses its own (a step off with locks alone stays).
 * The notes are the track's, one step's after another in their order, each no longer than to the next hit; of a track
 * without any the last chord played, a drum's its own */
static const char *const EUCLID_NAME[4] = {"HITS", "STEPS", "ROTATE", "ACCENT"};

static uint32_t euclid_value(uint32_t i)
{
    return vary_on(VARY_EUCLID) ? rnd.eu[i & 3u] : i == EU_STEPS ? euclid_steps0() : 0u;
}

static uint32_t euclid_most(uint32_t i)      /* a knob's end */
{
    const uint32_t steps = euclid_value(EU_STEPS);
    return i == EU_HITS ? steps : i == EU_STEPS ? TRK.length : i == EU_ROTATE ? steps - 1u : 100u;
}

static uint32_t euclid_place(uint32_t step)  /* a step's place in its round, 0 the first hit's */
{
    const uint32_t n = euclid_value(EU_STEPS);
    return (step % n + n - euclid_value(EU_ROTATE)) % n;
}

static int euclid_hit(uint32_t step)
{
    const uint32_t hits = euclid_value(EU_HITS);
    return euclid_place(step) * hits % euclid_value(EU_STEPS) < hits;
}

static void euclid_apply(void)
{
    const uint32_t t = rnd.track, len = TRK.length;
    const seq_track_t *src = &undo_pat.track[t];
    seq_step_t to[SEQ_STEPS];
    int8_t h[SEQ_STEPS];                     /* (1.12) a hit's chord on one voice: its lock on HARMONICS */
    const int chords = euclid_value(EU_HITS) && chord_type(t) && chord_engine(*track_engine(t));
    uint32_t from = len - 1u;                /* (the step whose notes the last hit had) */
    for (uint32_t i = 0; i < len; i++) {     /* (first, whole: the knobs hold until the pattern's count goes on) */
        to[i] = src->step[i];
        if (!euclid_value(EU_HITS))
            continue;
        to[i].on = 0;
        if (!euclid_hit(i))
            continue;
        uint32_t k = 0, next = i + 1u;
        do
            from = (from + 1u) % len;
        while (!src->step[from].on && ++k < len);
        h[i] = (int8_t)((int32_t)chord_last() - 1);
        if (src->step[from].on) {
            to[i] = src->step[from];
            h[i] = (int8_t)seq_lock_get(&undo_pat, t, from, SEQ_LK_OSC2);
        } else
            step_new(&to[i]);
        while (next < len && !euclid_hit(next))
            next++;
        if (to[i].len > next - i)
            to[i].len = (uint8_t)(next - i);
        if (euclid_place(i))
            to[i].vel = (uint8_t)(1u + (to[i].vel - 1u) * (125u - rnd.eu[EU_ACCENT]) / 125u);
    }
    const int full = vary_put(t);
    if (full < 0)
        return;
    for (uint32_t i = 0; i < len; i++) {     /* (a step at a time: the interrupts held off a moment each) */
        const uint32_t f = plat_lock();
        seq.pat.track[t].step[i] = to[i];
        if (src->step[i].on && !to[i].on)
            seq_lock_clear(&seq.pat, t, i);
        if (chords && to[i].on)
            seq_lock_set(&seq.pat, t, i, SEQ_LK_OSC2, h[i]);
        plat_unlock(f);
    }
    rnd.edits = seq.edits;
    if (full)
        app_say("LOCKS", "FULL");
}

static void euclid_turn(uint32_t i, int32_t e)
{
    char b[12];
    if (!vary_begin(VARY_EUCLID))
        return;
    uint8_t *const v = rnd.eu;
    const uint32_t was = v[EU_HITS];
    v[i] = (uint8_t)clamp((int32_t)v[i] + e, i == EU_STEPS, (int32_t)euclid_most(i));
    if (v[EU_HITS] > v[EU_STEPS])
        v[EU_HITS] = v[EU_STEPS];
    if (v[EU_ROTATE] >= v[EU_STEPS])
        v[EU_ROTATE] = (uint8_t)(v[EU_STEPS] - 1u);
    const int of = i <= EU_STEPS && v[EU_HITS];
    int_text(of ? v[EU_HITS] : v[i], b);
    if (of)
        text_num(b, " OF ", v[EU_STEPS]);
    else if (i == EU_ACCENT)
        text_cat(b, "%");
    app_say(of ? "EUCLID" : EUCLID_NAME[i], b);
    if (was || v[EU_HITS])                   /* (no hits asked yet: nothing changed) */
        euclid_apply();
}

static void vary_turn(uint32_t i, int32_t e)
{
    if (active_page == PAGE_EUCLID)
        euclid_turn(i, e);
    else
        random_turn(i, e);
}
