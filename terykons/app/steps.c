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

static void lock_hear(void)                  /* the step held first: its locks heard (none held: the others again) */
{
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        if (t != track_sel || !ui.lock_held)
            lock_heard[t].mask = 0;
    if (!ui.lock_held)
        return;
    uint8_t v[SEQ_LK_PARAMS];
    const uint32_t m = seq_lock_mask(&seq.pat, track_sel, lock_first(), v);
    for (uint32_t i = 0; i < SEQ_LK_PARAMS; i++)
        if (m >> i & 1u)
            lock_heard[track_sel].val[i] = v[i];
    lock_heard[track_sel].mask = m;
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
    const int32_t own = lock_own(t, p);
    int32_t v = own, full = 0;
    char a[24], b[16];
    uint32_t f = plat_lock();
    if (ui.lock_held) {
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
    text_cat(a, "LOCK ");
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
        if (active_page == PAGE_HOME) {      /* the grid */
            ui.step_held = (int8_t)s;
            ui.step_was_on = TRK.step[s].on;
            ui.step_edited = 0;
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
    } else {
        length_set((int32_t)TRK.length + e);
        int_text(TRK.length, t);
        app_say("LENGTH", t);
    }
}
