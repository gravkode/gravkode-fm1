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
    char n[8];
    note_name(t->note[0], b);
    if (t->n > 1u) {
        text_cat(b, "+");
        int_text((int32_t)t->n - 1, n);
        text_cat(b, n);
    }
}

static void step_say(uint32_t s)
{
    char a[16], b[16];
    a[0] = 0;
    text_cat(a, "STEP ");
    int_text((int32_t)s + 1, b);
    text_cat(a, b);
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
            char n[4];
            int_text(__builtin_popcount(m), n);
            text_cat(t, " LOCKS ");
            text_cat(t, n);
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
static void lock_turn(uint32_t p, uint32_t index, int32_t e)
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
    if (active_page == PAGE_OSC || active_page == PAGE_SHAPE || active_page == PAGE_CLICK ||
        active_page == PAGE_FILTER || active_page == PAGE_FLT_MOD || IS_ENV_PAGE(active_page)) {   /* (0.52: CUTOFF
                                                         * in Hz; 0.53 its FLT MOD; 0.58 CURVE as LIN, EXP; 0.59 the
                                                         * times in ms; 0.60 a drum's CLICK page) */
        text_cat(a, param_name(active_page, index));
        param_text(active_page, index, v, b);
    } else if (active_page == PAGE_PAN) {
        text_cat(a, "PAN");
        pan_text((uint32_t)v, b);
    } else if (active_page == PAGE_MIX_FLT) {
        text_cat(a, PARAM_NAME[PAGE_MIX_FLT][index]);
        if (index)
            int_text(v, b);
        else
            mix_flt_text((uint32_t)v, b, 1);
    } else {                                 /* (the mixer's VOL, SEND) */
        text_cat(a, PARAM_NAME[active_page][index]);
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

/* (0.62) a step's own lock turned on the steps held: its COND (ALGO), its SLIDE (K4) */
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

/* (0.62) the selected track's SPEED (SEQ held, K3 on SEQ's page): its step a 16th, an 8th, a quarter, a half */
static const char *const SPEED_NAME[4] = {"1/16", "1/8", "1/4", "1/2"};
static void speed_turn(int32_t e)
{
    const uint32_t sh = 2u * track_sel;
    const int32_t v = clamp((int32_t)(seq.pat.speed >> sh & 3u) + e, 0, 3);
    uint32_t f = plat_lock();
    seq.pat.speed = (uint16_t)((seq.pat.speed & ~(3u << sh)) | (uint32_t)v << sh);
    seq.sub[track_sel] = (uint8_t)(seq.pat_steps % (1u << v));   /* (0.63) its steps on the pattern's own: turned
                                              * while playing it stepped from the 16th it was turned on, between the
                                              * other tracks' (at 1/8 on the odd 16ths, each one swung), until STOP */
    seq.edits++;
    plat_unlock(f);
    ui.seq_used = 1;                         /* (SEQ let go: no step mode) */
    app_say("SPEED", SPEED_NAME[v]);
}

static void step_put_on(uint32_t s)          /* a step on: the last chord played (a drum: its note) */
{
    seq_step_t st = TRK.step[s];
    st.on = 1;
    st.n = SYNTH_IS_DRUM(track_sel) ? 1 : ui.last_n;   /* a drum: its note; a synth track: the last chord */
    for (uint32_t k = 0; k < SEQ_NOTES; k++)
        st.note[k] = SYNTH_IS_DRUM(track_sel) ? DRUM_NOTE[track_sel - SYNTH_S_TRACKS] : ui.last_chord[k];
    st.vel = ui.last_vel;
    st.len = 1;
    step_write(s, &st);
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
enum { HINT_SEQ = 1, HINT_EDIT };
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
    if (index == 0u) {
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
    } else if (ui.seq_down)                  /* (0.62) SEQ held: the track's SPEED */
        speed_turn(e);
    else {
        length_set((int32_t)TRK.length + e);
        int_text(TRK.length, t);
        app_say("LENGTH", t);
    }
}
