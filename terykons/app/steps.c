/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The steps: a white key's step, a step written, the length, a chord's name, the locks (their first, heard,
 * cleared, turned), a step put on and taken off, a step's key and knobs; SEQ's knobs.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* ------------------------------------------------------------ sequencer UI --- */
static const uint8_t WHITE_KEYS[16] = PLAT_WHITE_KEYS;
static const uint8_t BLACK_KEYS[11] = PLAT_BLACK_KEYS;

static int key_index(const uint8_t *keys, uint32_t n, uint32_t k)   /* a key's place among the white or black ones */
{
    for (uint32_t i = 0; i < n; i++)
        if (keys[i] == k)
            return (int)i;
    return -1;
}

static void step_write(uint32_t s, const seq_step_t *t)   /* a step changed (the audio interrupt reads them) */
{
    uint32_t f = plat_lock();
    TRK.step[s] = *t;
    seq.edits++;                             /* (unsaved: counted with the change, so no switch comes between) */
    plat_unlock(f);
    ui.redraw = 1;
}

static void length_set(int32_t length)       /* the selected track's LENGTH */
{
    uint32_t f = plat_lock();
    TRK.length = (uint8_t)clamp(length, 1, (int32_t)SEQ_STEPS);
    seq.edits++;
    plat_unlock(f);
}

static void chord_text(const seq_step_t *t, char *b)   /* "C4", or "C4+2" for a chord of three */
{
    note_name(t->note[0], b);
    if (t->n > 1u) {
        text_num(b, "+", (int32_t)t->n - 1);
    }
}

static void step_say(uint32_t s)
{
    char a[16], b[16];
    a[0] = 0;
    text_num(a, "STEP ", (int32_t)s + 1);
    if (TRK.step[s].on)
        chord_text(&TRK.step[s], b);
    else
        b[0] = 0, text_cat(b, "OFF");
    app_say(a, b);
}

/* the parameter locks. 0.53: in step mode (SEQ), on every page but SEQ's grid and the mixer's (its keys mute
 * and solo), the white keys are the steps of the view page (OCT- / OCT+ the others); a step held, the knobs that can
 * lock lock it, its locks heard while it is held; held as SEL opens the mixer, its VOL, SEND, PAN and FILTER too.
 * Recording live, a knob turned with REC held locks the step playing (the knobs' moves recorded). A step off can hold
 * locks too: its locks alone, no note. EDIT held and a white key: that step's locks cleared (HOME + SEQ undoes it).
 * (0.35..0.52: LOCK mode, EDIT held, the steps on every page; recording live, every knob turned) */
static uint32_t lock_first(void)            /* the first step held */
{
    return ui.view_page * SEQ_PAGE + (uint32_t)__builtin_ctz(ui.lock_held ? ui.lock_held : 1u);
}

static int lock_all_held(void)               /* (0.62) SEQ held, a lock on every step made: those heard */
{
    return !ui.lock_held && ui.step_held < 0 && ui.seq_down && ui.seq_used;
}

static void lock_hear(void)                  /* the step held first: its locks heard (none held: the others again);
                                              * (0.62) the pattern's under them, or, SEQ held, the pattern's alone */
{
    const int all = lock_all_held();
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        if (t != track_sel || (!ui.lock_held && !all))
            lock_heard[t].mask = 0;
    if (!ui.lock_held && !all)
        return;
    uint8_t v[SEQ_LK_PARAMS], w[SEQ_LK_PARAMS];
    const uint32_t m = all ? 0u : seq_lock_mask(&seq.pat, track_sel, lock_first(), v) & ~LK_STEP_ONLY;
    const uint32_t ma = seq_lock_mask_all(&seq.pat, track_sel, w);
    for (uint32_t i = 0; i < SEQ_LK_PARAMS; i++)
        if ((m | ma) >> i & 1u)
            lock_heard[track_sel].val[i] = m >> i & 1u ? v[i] : w[i];
    lock_heard[track_sel].mask = m | ma;
}

static void rec_keep(void);
static void pan_text(uint32_t v, char *t);
static void mix_flt_text(uint32_t v, char *t, int type);

static void lock_clear_step(uint32_t s)
{
    char t[8];
    if (!seq_lock_mask(&seq.pat, track_sel, s, 0))
        return;
    uint32_t f = plat_lock();
    undo_keep();                             /* (0.53: HOME + SEQ puts them back) */
    seq_lock_clear(&seq.pat, track_sel, (int32_t)s);
    seq.edits++;
    plat_unlock(f);
    lock_hear();
    int_text((int32_t)s + 1, t);
    app_say("LOCKS CLEARED", t);
    ui.redraw = 1;
}

static void held_say(uint32_t s)             /* a step held past the grid: STEP 3 LOCKS 2, its sound's name */
{
    char t[40];
    {
        int_text((int32_t)s + 1, t);
        const uint32_t m = seq_lock_mask(&seq.pat, track_sel, s, 0);
        if (m) {
            text_num(t, " LOCKS ", (int32_t)bits_of(m));
        }
        {                                    /* its sound, by its name */
            uint32_t e = 0;
            const int id = seq_lock_sound(&seq.pat, track_sel, s, &e);
            const char *nm = id >= 0 ? preset_title(&user_presets, e, SYNTH_IS_DRUM(track_sel), id) : 0;
            if (nm) {
                text_cat(t, " ");
                text_cat(t, nm);
            }
        }
        if (!TRK.step[s].on)
            text_cat(t, " OFF");
        app_say("STEP", t);
    }
}

/* a knob that can lock turned: its lock on each step held (from its value there, or the track's own), or, recording
 * live with REC held, on the step playing (heard at once) */
static void lock_turn(uint32_t page, uint32_t p, uint32_t index, int32_t e)
{
    const uint32_t t = track_sel;
    const int all = !ui.lock_held && !(ui.rec && seq.playing && ui.rec_down);   /* (0.62) SEQ held: every step's */
    if (all) {
        ui.seq_used = 1;                     /* (SEQ let go: no step mode) */
        sound_hear();                        /* (the pattern's sound, if it has one: its knobs) */
    }
    const int32_t own = lock_own(t, p);
    int32_t v = own, full = 0;
    char a[24], b[16];
    uint32_t f = plat_lock();
    if (all) {
        const int cur = seq_lock_get(&seq.pat, t, SEQ_STEP_ALL, p);
        v = clamp((cur >= 0 ? cur : own) + e, 0, lock_top(p));
        full = seq_lock_set(&seq.pat, t, SEQ_STEP_ALL, p, v) < 0;
    } else if (ui.lock_held) {
        ui.lock_touched |= ui.lock_held;     /* (0.53: let go, not a tap) */
        ui.step_edited = 1;
        for (uint32_t i = 0; i < SEQ_PAGE; i++)
            if (ui.lock_held >> i & 1u) {
                const uint32_t s = ui.view_page * SEQ_PAGE + i;
                const int cur = seq_lock_get(&seq.pat, t, s, p);
                v = clamp((cur >= 0 ? cur : own) + e, 0, lock_top(p));
                full |= seq_lock_set(&seq.pat, t, s, p, v) < 0;
            }
    } else {
        const int32_t s = seq.step[t];
        ui.rec_used = 1;                     /* (0.53: REC let go, still recording) */
        if (s < 0) {
            plat_unlock(f);
            return;
        }
        rec_keep();
        const int cur = seq_lock_get(&seq.pat, t, (uint32_t)s, p);
        v = clamp((cur >= 0 ? cur : own) + e, 0, lock_top(p));
        full = seq_lock_set(&seq.pat, t, (uint32_t)s, p, v) < 0;
        lock_seq[t].val[p] = (uint8_t)v;     /* (heard now, as the step plays) */
        lock_seq[t].mask |= 1u << p;
    }
    seq.edits++;
    plat_unlock(f);
    lock_hear();
    if (full) {
        app_say("LOCKS", "FULL");
        return;
    }
    a[0] = 0;
    text_cat(a, all ? "ALL " : "LOCK ");
    if (page == PAGE_OSC || page == PAGE_SHAPE || page == PAGE_CLICK ||
        page == PAGE_FILTER || page == PAGE_FLT_MOD || IS_ENV_PAGE(page)) {   /* (0.52: CUTOFF
                                                         * in Hz; 0.53 its FLT MOD; 0.58 CURVE as LIN, EXP; 0.59 the
                                                         * times in ms; 0.60 a drum's CLICK page) */
        text_cat(a, param_name(page, index));
        param_text(page, index, v, b);
    } else if (page == PAGE_PAN) {
        text_cat(a, "PAN");
        pan_text((uint32_t)v, b);
    } else if (page == PAGE_MIX_FLT) {
        text_cat(a, PARAM_NAME[PAGE_MIX_FLT][index]);
        if (index)
            int_text(v, b);
        else
            mix_flt_text((uint32_t)v, b, 1);
    } else {                                 /* (the mixer's VOL, SEND) */
        text_cat(a, PARAM_NAME[page][index]);
        int_text(v, b);
        if (index)
            text_cat(b, "%");
    }
    app_say(a, b);
}

/* (0.62) the track's locks on every step (SEQ held, EDIT): cleared (HOME + SEQ undoes it) */
static void lock_clear_all(void)
{
    if (!seq_lock_mask_all(&seq.pat, track_sel, 0)) {
        app_say("ALL STEPS", "NO LOCKS");
        return;
    }
    uint32_t f = plat_lock();
    undo_keep();
    seq_lock_clear_all(&seq.pat, track_sel);
    seq.edits++;
    plat_unlock(f);
    lock_hear();
    app_say("ALL LOCKS", "CLEARED");
    ui.redraw = 1;
}

/* (0.62) the steps held themselves (step mode's past the grid, the grid's one; not SEQ's, every step) */
static uint32_t steps_own(uint8_t *s)
{
    return ui.lock_held || ui.step_held >= 0 ? steps_held(s) : 0u;
}

/* (0.62) a step's condition (ALGO, a step held): the chances down to the left of ALWAYS, the rounds to its right */
static int32_t cond_index(int v)
{
    return v <= 0 ? 0 : v <= (int)SEQ_COND_PROB ? v - (int)SEQ_COND_RATIO : v - (int)SEQ_COND_PROB;
}

static int32_t cond_value(int32_t i)       /* (-1: none, ALWAYS) */
{
    return i < 0 ? (int32_t)SEQ_COND_RATIO + i : i > 0 ? (int32_t)SEQ_COND_PROB + i : -1;
}

/* (1.2) a step held and EDIT with it: K1..K4 the step's own, whatever the page: MICRO, RATCHET, COND, SLIDE */
static int step_own_down(void)
{
    return ui.edit_down && active_page != PAGE_LIVE && (ui.step_held >= 0 || (ui.step_mode && ui.lock_held));
}

static const uint8_t RATCHETS[7] = {1, SEQ_FLAM, 2, 3, 4, 6, 8};

static uint32_t ratchet_index(uint32_t n)
{
    uint32_t i = n < 2u ? 0u : n == SEQ_FLAM ? 1u : 2u;
    while (i > 1u && i + 1u < sizeof RATCHETS && RATCHETS[i + 1u] <= n)
        i++;
    return i;
}

static void micro_text(int32_t v, char *b)   /* "+12%", "0", "-50%" */
{
    b[0] = 0;
    if (v > 0)
        text_cat(b, "+");
    int_text(v, b + (v > 0));
    if (v)
        text_cat(b, "%");
}

static void ratchet_text(uint32_t n, char *b)   /* "X3", "FLAM", "OFF" */
{
    b[0] = 0;
    text_cat(b, n == SEQ_FLAM ? "FLAM" : n > 1u ? "X" : "OFF");
    if (n > 1u && n != SEQ_FLAM)
        int_text((int32_t)n, b + 1);
}

/* (1.2) the steps held played sooner or later (MICRO: a 16th's hundredths, EDIT + K1), and their notes repeated over
 * their length (RATCHET, EDIT + K2; 1.11: its first value a flam) */
static void step_time_turn(int ratchet, int32_t e)
{
    uint8_t st[SEQ_PAGE];
    char b[12];
    const uint32_t c = steps_own(st);
    if (!c)
        return;
    uint32_t n;
    int32_t micro = seq_lock_time(&seq.pat, track_sel, st[0], &n);
    if (ratchet)
        n = RATCHETS[clamp((int32_t)ratchet_index(n) + e, 0, (int32_t)sizeof RATCHETS - 1)];
    else
        micro = clamp(micro + e, -SEQ_MICRO_MAX, SEQ_MICRO_MAX);
    int full = 0;
    uint32_t f = plat_lock();
    for (uint32_t k = 0; k < c; k++) {       /* (the others' other half as it is) */
        uint32_t rk;
        const int32_t mk = seq_lock_time(&seq.pat, track_sel, st[k], &rk);
        full |= seq_lock_set_time(&seq.pat, track_sel, st[k], ratchet ? mk : micro, ratchet ? n : rk) < 0;
    }
    seq.edits++;
    plat_unlock(f);
    ui.lock_touched |= ui.lock_held;         /* (let go, not a tap) */
    ui.step_edited = 1;
    ui.redraw = 1;
    if (full) {
        app_say("LOCKS", "FULL");
        return;
    }
    if (ratchet)
        ratchet_text(n, b);
    else
        micro_text(micro, b);
    app_say(ratchet ? "RATCHET" : "MICRO", b);
}

/* (0.62) a step's own lock turned on the steps held: its COND (ALGO, or EDIT + K3), its SLIDE (EDIT + K4) */
static void step_lock_turn(uint32_t p, int32_t e)
{
    uint8_t st[SEQ_PAGE];
    char b[12];
    const uint32_t n = steps_own(st);
    if (!n)
        return;
    const int cur = seq_lock_get(&seq.pat, track_sel, st[0], p);
    int32_t v;
    if (p == SEQ_LK_COND)
        v = cond_value(clamp(cond_index(cur) + e, -(int32_t)SEQ_COND_PROB, (int32_t)(SEQ_COND_MAX - SEQ_COND_PROB)));
    else {
        v = clamp((cur < 0 ? 0 : cur) + e, 0, (int32_t)SEQ_SLIDE_MAX);
        if (!v)
            v = -1;
    }
    int full = 0;
    uint32_t f = plat_lock();
    for (uint32_t k = 0; k < n; k++)
        full |= seq_lock_set(&seq.pat, track_sel, st[k], p, v) < 0;
    seq.edits++;
    plat_unlock(f);
    ui.lock_touched |= ui.lock_held;         /* (let go, not a tap) */
    ui.step_edited = 1;
    ui.redraw = 1;
    if (full) {
        app_say("LOCKS", "FULL");
        return;
    }
    if (p == SEQ_LK_COND) {
        seq_cond_text(v < 0 ? 0u : (uint32_t)v, b);
        app_say("COND", b);
    } else {
        b[0] = 0;
        if (v < 0)
            text_cat(b, "OFF");
        else
            int_text(v, b);
        app_say("SLIDE", b);
    }
}

/* (0.77) a step held, OCT-: it copied, its notes, locks, condition, SLIDE and sound (the first held, of several).
 * On the grid a step off goes on as it is pressed: copied, it is off again, as it was */
static void step_copy(void)
{
    uint8_t st[SEQ_PAGE];
    char t[8];
    if (!steps_own(st))
        return;
    const uint32_t s = st[0];
    if (ui.step_held == (int8_t)s && !ui.step_was_on && TRK.step[s].on) {
        seq_step_t off = TRK.step[s];
        off.on = 0;
        step_write(s, &off);
        if (ui.put_h > -2)
            chord_lock(s, ui.put_h);
        ui.step_was_on = 1;                  /* (let go: no tap taking it off) */
    }
    step_clip.step = TRK.step[s];
    step_clip.mask = seq_lock_mask(&seq.pat, track_sel, s, step_clip.val);
    uint32_t e = 0;
    step_clip.engine = seq_lock_sound(&seq.pat, track_sel, s, &e) >= 0 ? (uint8_t)e : 0u;
    step_clip.micro = (int8_t)seq_lock_time(&seq.pat, track_sel, s, &e);
    step_clip.ratchet = (uint8_t)e;
    step_clip.drum = (uint8_t)SYNTH_IS_DRUM(track_sel);
    step_clip.have = 1;
    ui.lock_touched |= ui.lock_held;         /* (let go, not a tap) */
    ui.step_edited = 1;
    int_text((int32_t)s + 1, t);
    app_say("COPY STEP", t);
}

/* (0.77) steps held, OCT+: the step copied on each of them, their own notes and locks gone (HOME + SEQ undoes it);
 * the same kind of track only */
static void step_paste(void)
{
    uint8_t st[SEQ_PAGE];
    char t[16];
    const uint32_t c = steps_own(st), tr = track_sel;
    if (!c)
        return;
    if (!step_clip.have) {
        app_say("PASTE", "NOTHING COPIED");
        return;
    }
    if (step_clip.drum != SYNTH_IS_DRUM(tr)) {
        app_say("PASTE STEP", step_clip.drum ? "DRUM TRACKS ONLY" : "SYNTH TRACKS ONLY");
        return;
    }
    int32_t more = 0;                        /* (the locks it takes, less those it replaces) */
    for (uint32_t k = 0; k < c; k++)
        more += (int32_t)(bits_of(step_clip.mask) - bits_of(seq_lock_mask(&seq.pat, tr, st[k], 0)));
    if ((int32_t)seq.pat.nlocks + more > (int32_t)SEQ_LOCKS) {
        app_say("LOCKS FULL", "");
        return;
    }
    if ((step_clip.mask >> SEQ_LK_SOUND & 1u) &&
        sounds_named(tr, st, c, step_clip.engine, step_clip.val[SEQ_LK_SOUND]) > STEP_SOUNDS) {
        app_say("16 SOUNDS A PATTERN", "NO MORE");
        return;
    }
    seq_step_t s1 = step_clip.step;
    if (SYNTH_IS_DRUM(tr))                   /* (a drum's steps: its own note) */
        for (uint32_t k = 0; k < SEQ_NOTES; k++)
            s1.note[k] = DRUM_NOTE[tr - SYNTH_S_TRACKS];
    uint32_t f = plat_lock();
    if (ui.step_held >= 0 && !ui.step_was_on) {   /* (the grid's step put on by its press: kept for UNDO as it was) */
        TRK.step[ui.step_held].on = 0;
        if (ui.put_h > -2)
            seq_lock_set(&seq.pat, tr, (uint32_t)ui.step_held, SEQ_LK_OSC2, ui.put_h);
    }
    undo_keep();
    for (uint32_t k = 0; k < c; k++) {
        TRK.step[st[k]] = s1;
        seq_lock_clear(&seq.pat, tr, st[k]);
        for (uint32_t q = 0; q < SEQ_LK_PARAMS; q++)
            if (step_clip.mask >> q & 1u) {
                if (q == SEQ_LK_SOUND)
                    seq_lock_set_sound(&seq.pat, tr, st[k], step_clip.engine, step_clip.val[q]);
                else
                    seq_lock_set(&seq.pat, tr, st[k], q, step_clip.val[q]);
            }
        seq_lock_set_time(&seq.pat, tr, st[k], step_clip.micro, step_clip.ratchet);
    }
    seq.edits++;
    plat_unlock(f);
    if (ui.step_held >= 0)
        ui.step_was_on = 1;                  /* (the grid's step: let go, no tap taking it off) */
    ui.lock_touched |= ui.lock_held;
    ui.step_edited = 1;
    lock_hear();
    ui.redraw = 1;
    t[0] = 0;
    if (c > 1u) {
        text_num(t, "", (int32_t)c);
        text_cat(t, " STEPS");
    } else {
        text_num(t, "STEP ", (int32_t)st[0] + 1);
    }
    app_say("PASTE", t);
}

/* (0.77) SEQ held, K3 (where LENGTH is): the selected track's LENGTH doubled, its steps and locks again after them
 * (right), or halved, the steps past it kept, not played (left); a detent each. HOME + SEQ undoes them, from the
 * first of a hold */
static void length_double(int32_t e)
{
    char t[8];
    ui.seq_used = 1;                         /* (SEQ let go: no step mode) */
    for (int32_t i = 0; i < (e < 0 ? -e : e); i++) {
        const uint32_t len = TRK.length;
        if (e > 0 && 2u * len > SEQ_STEPS) {
            app_say("LENGTH", len == SEQ_STEPS ? "64, THE MOST" : "NO DOUBLE PAST 64");
            return;
        }
        if (e < 0 && len < 2u) {
            app_say("LENGTH", "1, THE LEAST");
            return;
        }
        int r = 0;
        uint32_t f = plat_lock();
        if (!ui.len_kept)
            undo_keep();
        ui.len_kept = 1;
        if (e > 0)
            r = seq_track_double(&seq.pat, track_sel);
        else
            TRK.length = (uint8_t)(len / 2u);
        seq.edits++;
        plat_unlock(f);
        if (r) {
            app_say("LOCKS FULL", "");
            return;
        }
        int_text(TRK.length, t);
        app_say(e > 0 ? "DOUBLE" : "HALF", t);
    }
    ui.redraw = 1;
}

/* (0.62) the selected track's SPEED (SEQ held, K3 on SEQ's page): its step a 16th, an 8th, a quarter, a half */
static const char *const SPEED_NAME[4] = {"1/16", "1/8", "1/4", "1/2"};
static void speed_turn(int32_t e)
{
    const uint32_t sh = 2u * track_sel;
    const int32_t v = clamp((int32_t)(seq.pat.speed >> sh & 3u) + e, 0, 3);
    uint32_t f = plat_lock();
    const uint32_t was = seq.pat.speed;
    seq.pat.speed = (uint16_t)((was & ~(3u << sh)) | (uint32_t)v << sh);
    seq_speeds(&seq, was);
    seq.edits++;
    plat_unlock(f);
    if (ui.seq_down) ui.seq_used = 1;
    app_say("SPEED", SPEED_NAME[v]);
}

static void step_new(seq_step_t *st)         /* a new step on the selected track: the last chord played (a drum: its note) */
{
    st->on = 1;
    st->n = SYNTH_IS_DRUM(track_sel) ? 1 : ui.last_n;
    for (uint32_t k = 0; k < SEQ_NOTES; k++)
        st->note[k] = SYNTH_IS_DRUM(track_sel) ? DRUM_NOTE[track_sel - SYNTH_S_TRACKS] : ui.last_chord[k];
    st->vel = ui.last_vel;
    st->len = 1;
}

static void step_put_on(uint32_t s)
{
    seq_step_t st = TRK.step[s];
    step_new(&st);
    step_write(s, &st);
    ui.put_h = -2;
    if (chord_last()) {                      /* (1.12) its chord on one voice */
        ui.put_h = (int8_t)seq_lock_get(&seq.pat, track_sel, s, SEQ_LK_OSC2);
        chord_lock(s, (int32_t)chord_last() - 1);
    }
}

static void step_take_off(uint32_t s)        /* a step off, its locks with it (0.35; 0.53: HOME + SEQ undoes it) */
{
    seq_step_t st = TRK.step[s];
    if (seq_lock_mask(&seq.pat, track_sel, s, 0))
        lock_clear_step(s);                  /* (first: the pattern kept for UNDO with the step on) */
    else {                                   /* (a step alone: HOME + SEQ puts it back too) */
        uint32_t f = plat_lock();
        undo_keep();
        plat_unlock(f);
    }
    st.on = 0;
    step_write(s, &st);
}

/* a white key in step mode (0.53: on every page but the mixer's): its step held. On SEQ's grid a step off goes on
 * when pressed (the last chord played), K1..K3 its NOTE, VELOCITY, DURATION, and one on goes off when tapped (let go
 * untouched, within STEP_TAP_MS); on another page the knobs that can lock lock the steps held (an off one stays off:
 * its locks alone), and a step tapped goes on or off. Held longer, untouched: looked at (its locks, its sound), as it
 * was. With SEQ held, the last step */
#define STEP_TAP_MS 400u
#define HINT_MS 400u                         /* SEQ or EDIT held this long, nothing done: its hint (EDIT let go
                                              * then: no page; 0.35..0.52 LOCK mode, 0.53 a word on the locks) */
enum { HINT_SEQ = 1, HINT_EDIT, HINT_STEP };   /* (1.2: EDIT with a step held, said and not drawn: the knobs'
                                              * tiles show it) */
static void hint_say(void);
static void step_key(uint32_t i, int down)
{
    const uint32_t s = ui.view_page * SEQ_PAGE + i;
    const uint16_t bit = (uint16_t)(1u << i);
    if (down) {
        ui.lock_held |= bit;
        ui.lock_touched &= (uint16_t)~bit;
        ui.held_at[i] = plat_ms();
        ui.grid_keys &= (uint16_t)~bit;
        if (active_page == PAGE_HOME) {      /* the grid */
            ui.step_held = (int8_t)s;
            ui.step_was_on = TRK.step[s].on;
            ui.step_edited = 0;
            ui.grid_keys |= bit;
            ui.grid_was_on = (uint16_t)(ui.step_was_on ? ui.grid_was_on | bit : ui.grid_was_on & ~bit);
            if (!ui.step_was_on)
                step_put_on(s);
            step_say(s);
        } else
            held_say(s);
    } else {
        if (!(ui.lock_held & bit))           /* (the steps let go meanwhile) */
            return;
        const int touched = (ui.lock_touched & bit) || plat_ms() - ui.held_at[i] >= STEP_TAP_MS;   /* (or looked
                                                                         * at, 0.53) */
        ui.lock_held &= (uint16_t)~bit;
        if (ui.step_held == (int8_t)s) {     /* (pressed on the grid) */
            if (ui.step_was_on && !ui.step_edited && !touched) {
                step_take_off(s);
                step_say(s);
            }
            ui.step_held = -1;
        } else if (ui.grid_keys & bit) {     /* (0.63) pressed on the grid, another step's key down since (it is the
                                              * one held now): as the grid has it, a step that was on goes off when
                                              * tapped, one this press put on stays on. It went through the tap
                                              * below: two steps put on with fingers overlapping, the first went
                                              * off again */
            if ((ui.grid_was_on & bit) && !touched) {
                step_take_off(s);
                step_say(s);
            }
        } else if (!touched) {               /* past the grid, a tap: on or off */
            if (TRK.step[s].on)
                step_take_off(s);
            else
                step_put_on(s);
            step_say(s);
        }
    }
    lock_hear();
    ui.redraw = 1;
}

/* the held step's knobs: K1 its notes (a semitone a detent), K2 its velocity, K3 its length in steps */
static void step_turn(uint32_t index, int32_t e)
{
    const uint32_t s = (uint32_t)ui.step_held;
    seq_step_t st = TRK.step[s];
    char t[16];
    uint32_t h = 0;
    if (index == 0u) {
        if (scale_keys())                    /* (1.12) */
            chord_move(&st, s, e, &h);
        else
            for (uint32_t k = 0; k < st.n; k++)
                st.note[k] = (uint8_t)clamp((int32_t)st.note[k] + e, 0, 127);
        chord_text(&st, t);
        app_say("NOTE", t);
    } else if (index == 1u) {
        st.vel = (uint8_t)clamp((int32_t)st.vel + e, 1, 127);
        int_text(st.vel, t);
        app_say("VELOCITY", t);
    } else {
        st.len = (uint8_t)clamp((int32_t)st.len + e, 1, (int32_t)SEQ_STEPS);
        int_text(st.len, t);
        app_say("DURATION", t);
    }
    ui.step_edited = 1;
    step_write(s, &st);
    if (h)
        chord_lock(s, (int32_t)h - 1);
}

/* the song's tempo set (TEMPO turned, tapped); (0.57) a pattern with its own (a demo's), its own too: an edit of it,
 * saved with it */
static void tempo_put(int32_t bpm)
{
    seq.bpm = (uint16_t)clamp(bpm, SEQ_BPM_MIN, SEQ_BPM_MAX);
    if ((seq.pat.flags & SEQ_PAT_TEMPO) && seq.pat.bpm != seq.bpm) {
        uint32_t f = plat_lock();
        seq.pat.bpm = seq.bpm;
        seq.edits++;
        plat_unlock(f);
    }
}

/* SEQ's knobs: K1 TEMPO, K2 SWING, K3 LENGTH */
static void seq_turn(uint32_t index, int32_t e)
{
    char t[12];
    if (index == 0u) {                       /* the song's (a setting) */
        tempo_put((int32_t)seq.bpm + e);
        int_text(seq.bpm, t);
        app_say("TEMPO", t);
        set_dirty = 1;
    } else if (index == 1u) {                /* the selected track's own; SEQ held: the pattern's, every track's */
        const int all = ui.seq_down;
        uint32_t f = plat_lock();
        if (all) {
            seq.pat.swing = (uint8_t)clamp((int32_t)seq.pat.swing + e, SEQ_SWING_MIN, SEQ_SWING_MAX);
            for (uint32_t k = 0; k < SEQ_TRACKS; k++)
                seq.pat.track[k].swing = 0;
        } else
            TRK.swing = (uint8_t)clamp((int32_t)seq_track_swing(&seq.pat, track_sel) + e, SEQ_SWING_MIN, SEQ_SWING_MAX);
        seq.edits++;
        plat_unlock(f);
        if (all)
            ui.seq_used = 1;                 /* (SEQ let go: no step mode) */
        int_text((int32_t)seq_track_swing(&seq.pat, track_sel), t);
        text_cat(t, "%");
        app_say(all ? "SWING ALL" : "SWING", t);
    } else if (ui.seq_down)                  /* (0.77) SEQ held: the track doubled or halved (0.62..0.76: its SPEED,
                                              * K4's since 0.70) */
        length_double(e);
    else {                                   /* (1.14) to 16 a step a detent, then 32 and 64 (any other: SEQ and a key) */
        int32_t n = TRK.length;
        for (; e; e += e < 0 ? 1 : -1)
            n = e < 0 ? (n > 32 ? 32 : n > 16 ? 16 : n - 1) : n < 16 ? n + 1 : n < 32 ? 32 : 64;
        length_set(n);
        int_text(TRK.length, t);
        app_say("LENGTH", t);
    }
}
