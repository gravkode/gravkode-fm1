/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The presets' browser (PRESET turned): the kinds, a sound chosen and heard; a step's own sound chosen there; the steps'
 * sounds heard; a preset saved into its slot, and the presets written once quiet.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* the presets' browser (PRESET turned): the sounds the selected track can play, by kind (1.14; until then all in one list,
 * engine after engine): a synth track's BASS, LEAD, PAD ..., a drum's KICK, SNARE, HAT, OPEN HAT, the user's own last
 * (MINE). It opens on the kind of the sound playing, PRESET staying in it, engine after engine in ALGO's order; OCT-/+ the
 * next kind. Each one chosen plays at once, the other tracks going on; HOME + SEQ puts back the sound it opened on. It
 * closes 3 s after the last turn, or as a page opens or another track is chosen, keeping the sound chosen */
#define PB_MAX (GRAV_ENGINE_SYNTHS * (PRESET_FACTORY + 3u) + PRESET_USERS)
static struct {
    uint8_t open, track, tab, at, shown;     /* (at, shown: its sound's place in its kind, and how many) */
    uint8_t step;                            /* a step held: its sound chosen (SEQ_LK_SOUND), not the track's */
    uint8_t kept;                            /* (1.16) a sound chosen: the one before it is in undo_snd (HOME + SEQ) */
    uint8_t full;                            /* (no room for one more step's sound: said in its foot) */
    uint16_t list[PB_MAX + 1u];              /* engine << 8 | id (PB_OWN: the track's own sound, a step's first) */
    uint16_t n;
    int16_t sel, from;                       /* the one playing; the one PRESET chose last, or it opened on */
    uint32_t until;
} pb;
#define PB_OWN 0xFFFFu

static uint32_t pb_engine(int32_t i) { return pb.list[i] >> 8; }
static int pb_id(int32_t i) { return pb.list[i] & 0xFF; }
static uint32_t pb_tabs(void) { return SYNTH_IS_DRUM(pb.track) ? 5u : (uint32_t)PRESET_CAT_USER + 1u; }
static const char *pb_tab_name(uint32_t i)
{
    static const char *const DRUMS[5] = {"KICK", "SNARE", "HAT", "OPEN HAT", "MINE"};
    return SYNTH_IS_DRUM(pb.track) ? DRUMS[i] : PRESET_CATEGORY[i];
}

static uint32_t pb_tab(int32_t i)            /* a sound's kind: its tab */
{
    const int id = pb_id(i), kind = grav_drum_kind(pb_engine(i));
    const uint32_t c = preset_category(pb_engine(i), id);
    if (!SYNTH_IS_DRUM(pb.track))
        return c;
    /* (a hat's: open the banks' own open ones, and of the factory's INIT and the third, whose DECAY is 50 or more) */
    return c == PRESET_CAT_USER ? 4u : (uint32_t)kind + (kind == 2 && (id >= PRESET_OPEN || !(id & ~2)));
}
static int pb_shown(int32_t i) { return pb.list[i] == PB_OWN || pb_tab(i) == pb.tab; }

static void pb_open(void)
{
    const uint32_t t = track_sel, drum = SYNTH_IS_DRUM(t), e = *track_engine(t);
    preset_t p;
    ui.tracks_until = ui.patterns_until = 0;   /* (the track's card, the patterns' panel: the list in their place) */
    pb.n = 0;
    pb.step = pb.full = 0;
    pb.track = (uint8_t)t;
    for (uint32_t i = 0; i < (drum ? 6u : GRAV_ENGINE_COUNT); i++) {
        const uint32_t en = grav_engine_at((int)drum, i);
        /* (a drum's engine on a synth track: only what the user saved with it there before 1.14) */
        for (int j = i < GRAV_ENGINE_SYNTHS ? 0 : 10; j < PRESET_END - 1 && pb.n < PB_MAX; j++) {
            const int id = j < 4 ? j : j < 10 ? PRESET_CLUB + j - 4 : j - 6;
            if (preset_get(&user_presets, en, (int)drum, id, &p))
                pb.list[pb.n++] = (uint16_t)(en << 8 | (uint32_t)id);
        }
    }
    /* the sound playing, else its engine's first (a hat's: of its kind, by its DECAY) */
    const int kind = drum ? grav_drum_kind(e) : 0;
    const uint32_t now = (uint32_t)kind + (kind == 2 && osc_params[t][1] >= 45);
    int found = 0;
    pb.sel = 0;
    for (int32_t i = pb.n; i--;) {
        if (pb_engine(i) != e)
            continue;
        const int hit = pb_id(i) == preset_id[t];
        if (hit || (!found && (!drum || pb_tab(i) == now)))
            pb.sel = (int16_t)i;
        found |= hit;
    }
    pb.from = pb.sel;
    pb.tab = (uint8_t)pb_tab(pb.sel);
    pb.kept = 0;
    pb.open = pb.n > 0;
}

/* the steps held (step mode's on the page shown; SEQ alone held: every step, SEQ_STEP_ALL, and SEQ used): how
 * many, which */
static uint32_t steps_held(uint8_t *s)
{
    uint32_t n = 0;
    if (ui.seq_down && !ui.lock_held && ui.step_held < 0) {   /* (0.62) SEQ held: every step, the pattern's */
        s[n++] = SEQ_STEP_ALL;
        ui.seq_used = 1;
    } else if (ui.lock_held) {
        for (uint32_t i = 0; i < SEQ_PAGE; i++)
            if (ui.lock_held >> i & 1u)
                s[n++] = (uint8_t)(ui.view_page * SEQ_PAGE + i);
    } else if (ui.step_held >= 0)
        s[n++] = (uint8_t)ui.step_held;
    return n;
}

static uint32_t sounds_named(uint32_t t, const uint8_t *st, uint32_t count, uint32_t e, uint32_t id)           /* the sounds the pattern's steps name, each once */
{
    uint16_t seen[STEP_SOUNDS + 1u];
    seen[0] = (uint16_t)((uint32_t)SYNTH_IS_DRUM(t) << 15 | e << 7 | id);
    uint32_t n = 1;
    for (uint32_t i = 0; i < seq.pat.nlocks && n <= STEP_SOUNDS; i++) {
        const seq_lock_t *l = &seq.pat.lock[i];
        if ((SEQ_LOCK_PARAM(l->key) & ~SEQ_LK_ALL) != SEQ_LK_SOUND)   /* (0.62: the pattern's too) */
            continue;
        if (SEQ_LOCK_TRACK(l->key) == t) {
            const uint8_t step = SEQ_LOCK_PARAM(l->key) & SEQ_LK_ALL ? SEQ_STEP_ALL : (l->key >> 4) & 63u;
            uint32_t j = 0;
            while (j < count && st[j] != step) j++;
            if (j < count) continue;
        }
        const uint16_t k = (uint16_t)((uint32_t)SYNTH_IS_DRUM(SEQ_LOCK_TRACK(l->key)) << 15 | (uint32_t)l->rsv << 7 | l->value);
        uint32_t j = 0;
        while (j < n && seen[j] != k)
            j++;
        if (j == n)
            seen[n++] = k;
    }
    return n;
}

static void step_sounds_update(void);
static void sound_hear(void);

static void step_sound_set(int32_t i)        /* the steps held: sound i of the browser's (PB_OWN: none) */
{
    uint8_t st[SEQ_PAGE];
    char a[24];
    const uint32_t n = steps_held(st), t = pb.track;
    const int own = pb.list[i] == PB_OWN;
    ui.lock_touched |= ui.lock_held;
    ui.step_edited = 1;
    pb.full = !own;
    if (!own) {
        uint32_t extra = 0;
        for (uint32_t k = 0; k < n; k++) {
            uint32_t engine;
            extra += seq_lock_sound(&seq.pat, t, st[k], &engine) < 0;
        }
        if (seq.pat.nlocks + extra > SEQ_LOCKS) {
            app_say("LOCKS FULL", "");
            return;
        }
        if (sounds_named(t, st, n, pb_engine(i), pb_id(i)) > STEP_SOUNDS) {
            app_say("16 SOUNDS A PATTERN", "NO MORE");
            return;
        }
    }
    pb.sel = (int16_t)i;
    pb.full = 0;
    uint32_t f = plat_lock();
    for (uint32_t k = 0; k < n; k++)
        seq_lock_set_sound(&seq.pat, t, st[k], own ? 0u : pb_engine(i), own ? -1 : pb_id(i));
    seq.edits++;
    plat_unlock(f);
    {
        a[0] = 0;
        if (n && st[0] == SEQ_STEP_ALL)      /* (0.62: the pattern's sound of the track) */
            text_cat(a, "ALL STEPS");
        else {
            text_num(a, "STEP ", n ? st[0] + 1 : 0);
        }
        app_say(a, own ? "OWN SOUND" : preset_title(&user_presets, pb_engine(i), SYNTH_IS_DRUM(t), pb_id(i)));
    }
    step_sounds_update();
    sound_hear();
    ui.redraw = 1;
}

static void pb_apply(int32_t i)              /* the track's sound: browser's i, the one before the first kept for UNDO */
{
    if (undo_room()) {
        if (!pb.kept)
            sound_keep(pb.track, &undo_snd);
        pb.kept = undo_sound = 1;
        undo_done = 0;
    }
    preset_apply(pb.track, pb_engine(i), pb_id(i));
}

static void pb_close(void)
{
    if (!pb.open)
        return;
    pb.open = 0;
    ui.redraw = 1;
}

static void pb_pick(int32_t i)               /* its sound i, at once */
{
    pb.until = plat_ms() + 3000u;
    if (pb.step) {                           /* the steps held: their sound */
        if (i != pb.sel)
            step_sound_set(i);
        ui.redraw = 1;
        return;
    }
    if (i == pb.sel && preset_id[pb.track] == pb_id(i) && *track_engine(pb.track) == pb_engine(i))
        return;
    pb.sel = (int16_t)i;
    pb_apply(i);
}

static void pb_move(int32_t e)               /* the next sound of its kind (or before), round */
{
    int32_t i = pb.sel;
    for (int32_t k = 0; k < (e < 0 ? -e : e); k++)
        do
            i = (i + (e < 0 ? pb.n - 1 : 1)) % pb.n;
        while (!pb_shown(i));
    pb.from = (int16_t)i;
    pb_pick(i);
}

static void pb_kind(int32_t e)               /* (1.14) OCT-/+: the next kind there is a sound of, round: its first; back on
                                              * the kind PRESET was last turned in, the sound chosen there */
{
    const uint32_t n = pb_tabs();
    const uint8_t was = pb.tab;
    int32_t at = -1;
    while (at < 0) {
        pb.tab = (uint8_t)((pb.tab + n + (uint32_t)e) % n);
        for (int32_t i = pb.n; i-- > pb.step;)   /* (a step's first is OWN SOUND) */
            if (pb_tab(i) == pb.tab && at != pb.from)
                at = i;
    }
    app_say("SOUNDS", pb_tab_name(pb.tab));
    pb_pick(at);
    if (pb.sel != at)                        /* (a step's, no room for it: where it was) */
        pb.tab = was;
}

/* a step held, PRESET turned: the browser for its sound, the track's own sound first (OWN SOUND: none), then
 * every sound the track can play; it starts on the step's sound, else on the track's (the first turn: the next) */
static void step_sound_open(void)
{
    uint8_t st[SEQ_PAGE];
    const uint32_t n = steps_held(st);
    if (!n)
        return;
    pb_open();
    if (!pb.open)
        return;
    memmove(&pb.list[1], &pb.list[0], pb.n * sizeof pb.list[0]);
    pb.list[0] = (uint16_t)PB_OWN;
    pb.n++;
    pb.sel++;
    pb.step = 1;
    const uint32_t f = plat_lock();
    undo_keep();                             /* (HOME + SEQ: the steps' sounds as they were) */
    plat_unlock(f);
    uint32_t e = 0;
    const int id = seq_lock_sound(&seq.pat, pb.track, st[0], &e);
    if (id >= 0)                             /* (the first held's sound, where it is) */
        for (int32_t i = 1; i < pb.n; i++)
            if (pb_engine(i) == e && pb_id(i) == id)
                pb.sel = (int16_t)i;
    pb.from = pb.sel;
    pb.tab = (uint8_t)pb_tab(pb.sel);
    pb.until = plat_ms() + 3000u;
}

/* the sounds the pattern's steps name, ready (and the next one's, queued: in from its first step): those no
 * longer named let go, the new ones read from the presets (each copied in under the lock: the audio interrupt may be
 * playing another); again whenever the pattern, its locks, the one queued or the user's sounds change */
static uint32_t sound_gen;                   /* the user's sounds changed (a slot saved) */
static void sounds_collect(const seq_pattern_t *pt, uint8_t *we, int8_t *wid, uint8_t *wd, uint32_t *n)
{                                            /* the sounds its steps name, each once, after those already there (0.57:
                                              * STEP_SOUNDS of its own at most, so the next one's have room too) */
    const uint32_t top = *n + STEP_SOUNDS < STEP_SOUND_SLOTS ? *n + STEP_SOUNDS : STEP_SOUND_SLOTS;
    for (uint32_t i = 0; i < pt->nlocks && *n < top; i++) {
        const seq_lock_t *l = &pt->lock[i];
        if ((SEQ_LOCK_PARAM(l->key) & ~SEQ_LK_ALL) != SEQ_LK_SOUND)   /* (0.62: the pattern's too) */
            continue;
        const uint8_t d = (uint8_t)SYNTH_IS_DRUM(SEQ_LOCK_TRACK(l->key));
        uint32_t j = 0;
        while (j < *n && !(we[j] == l->rsv && wid[j] == (int8_t)l->value && wd[j] == d))
            j++;
        if (j == *n) {
            we[*n] = l->rsv;
            wid[*n] = (int8_t)l->value;
            wd[(*n)++] = d;
        }
    }
}
static void step_sounds_update(void)
{
    static uint32_t edits = 0xFFFFFFFFu, gen = 0xFFFFFFFFu;
    static uint8_t pattern = 0xFFu;
    static uint8_t queued = SEQ_NO_PATTERN;
    static uint8_t waits, stale;             /* (1.6.1) a sound kept for a note of the pattern before; whose then */
    uint8_t we[STEP_SOUND_SLOTS], wd[STEP_SOUND_SLOTS];
    int8_t wid[STEP_SOUND_SLOTS];
    uint32_t n = 0;
    const seq_pattern_t *next = seq.next != SEQ_NO_PATTERN && seq.next_ready ? seq.next_src : 0;
    if (next && !seq_locks_valid(next))      /* (one saved before its locks: none) */
        next = 0;
    /* The staging buffer address is shared by all queued patterns. */
    const uint8_t slot = next ? seq.next : SEQ_NO_PATTERN;
    if (seq.edits == edits && seq.pattern == pattern && sound_gen == gen && slot == queued &&
        !(waits && lock_stale != stale))
        return;
    const int fresh = sound_gen != gen;
    edits = seq.edits;
    pattern = seq.pattern;
    gen = sound_gen;
    queued = slot;
    uint32_t f = plat_lock();                /* (the pattern as the interrupt has it) */
    waits = 0;
    stale = lock_stale;
    sounds_collect(&seq.pat, we, wid, wd, &n);   /* the one playing's, then the next one's */
    if (next)
        sounds_collect(next, we, wid, wd, &n);
    for (uint32_t i = 0; i < STEP_SOUND_SLOTS; i++) {   /* those not named (or changed) let go */
        uint32_t j = 0;
        while (j < n && !(we[j] == step_sound[i].engine && wid[j] == step_sound[i].id && wd[j] == step_sound[i].drum))
            j++;
        for (uint32_t t = 0; t < SYNTH_TRACKS && j == n && !fresh; t++)   /* (1.6.1: but one a note of the pattern
                                              * before still sounds with: it changed to the track's own) */
            if ((stale >> t & 1u) && step_sound[i].used && (snd_seq[t] == i + 1u || snd_pat[t] == i + 1u)) {
                waits = 1;
                j = STEP_SOUND_SLOTS + 1u;
            }
        if (step_sound[i].used && (j == n || fresh)) {
            step_sound[i].used = 0;
            for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
                if (snd_seq[t] == i + 1u) snd_seq[t] = 0;
                if (snd_heard[t] == i + 1u) snd_heard[t] = 0;
                if (snd_pat[t] == i + 1u) snd_pat[t] = 0;   /* (0.63: the pattern's too; the slot's next sound,
                                                            * another's, played on the track until then) */
            }
        }
    }
    plat_unlock(f);
    for (uint32_t j = 0; j < n; j++) {       /* the new ones */
        preset_t p;
        step_sound_t ss;
        uint32_t i = 0;
        if (step_sound_find(we[j], wid[j], wd[j]) || !preset_get(&user_presets, we[j], wd[j], wid[j], &p))
            continue;
        while (i < STEP_SOUND_SLOTS && step_sound[i].used)
            i++;
        if (i == STEP_SOUND_SLOTS)
            break;
        memset(&ss, 0, sizeof ss);
        ss.used = 1;
        ss.engine = we[j];
        ss.id = wid[j];
        ss.drum = wd[j];
        ss.mod_set = p.mod_set;
        memcpy(ss.osc, p.osc, 3);
        ss.tune = p.drum ? p.tune : 50u;
        memcpy(ss.shape, p.shape, 3);
        memcpy(ss.lfo, p.lfo, 3);
        preset_env(&p, ss.env);                  /* (0.58: SUSTAIN, CURVE too) */
        memcpy(ss.flt, preset_filter(&p), PRESET_FLT_N);
        ss.vel = (uint8_t)preset_vel(&p);        /* (0.62) */
        memcpy(ss.chr, preset_chr(&p), PRESET_CHR_N);   /* (0.71) */
        ss.controls = p.controls;
        f = plat_lock();
        step_sound[i] = ss;
        plat_unlock(f);
    }
}

/* the step held, heard: its sound over the one playing; a step without one held on a page that locks (0.53:
 * step mode's past SEQ's grid; LOCK mode's until 0.52), the track's own (as it plays it); on the grid, only a sound of
 * its own */
static uint32_t lock_first(void);
static void sound_hear(void)
{
    uint8_t h[SYNTH_TRACKS];
    int32_t st = -1;
    memset(h, 0, sizeof h);
    if (ui.lock_held)
        st = (int32_t)lock_first();
    else if (ui.step_held >= 0)
        st = ui.step_held;
    else if (ui.seq_down && ui.seq_used)     /* (0.62) SEQ held, a lock on every step made: the pattern's */
        st = SEQ_STEP_ALL;
    if (st >= 0) {
        uint32_t e = 0;
        int id = st == SEQ_STEP_ALL ? -1 : seq_lock_sound(&seq.pat, track_sel, (uint32_t)st, &e);
        if (id < 0)                          /* (0.62: none of its own, the pattern's) */
            id = seq_lock_sound(&seq.pat, track_sel, SEQ_STEP_ALL, &e);
        h[track_sel] = id >= 0 ? (uint8_t)step_sound_find(e, id, SYNTH_IS_DRUM(track_sel)) : 0u;
        if (!h[track_sel] && ((ui.lock_held && active_page != PAGE_HOME) || st == SEQ_STEP_ALL))
            h[track_sel] = SND_OWN;
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        if (snd_heard[t] != h[t])
            snd_heard[t] = h[t];
}

static void preset_turn(int32_t e)           /* PRESET: the browser, and the next sound in it (0.51: a step held,
                                              * the step's sound) */
{
    uint8_t held[SEQ_PAGE];
    if (steps_held(held)) {
        if (!pb.open || !pb.step || pb.track != track_sel)
            step_sound_open();
        if (pb.open && pb.step && e)
            pb_move(e);
        return;
    }
    if (pb.open && pb.step)
        pb_close();
    if (!pb.open || pb.track != track_sel) {
        pb_open();
        if (pb.open && pb_id(pb.sel) != preset_id[track_sel] && !ui.edit_down) {   /* (a sound of no preset: the first
                                                                  * step lands on its engine's first) */
            pb_pick(pb.sel);
            e -= e < 0 ? -1 : 1;
        }
    }
    if (pb.open && e) {
        if (ui.edit_down && !ui.home_down) {   /* EDIT + PRESET: the next kind, as OCT-/+ (1.14; until then engine) */
            ui.edit_used = 1;
            pb_kind(e < 0 ? -1 : 1);
        } else
            pb_move(e);
    }
}

static void preset_save_slot(uint32_t slot)
{
    preset_t p;
    preset_capture(track_sel, &p);
    const char *name = preset_place(ui.place);   /* the place SELECT chose (its first ten letters kept as the
                                                  * name too, for what reads the record alone) */
    for (uint32_t i = 0; i + 1u < sizeof p.name && name[i]; i++)
        p.name[i] = name[i];
    p.place = (uint8_t)(ui.place + 1u);
    if (!preset_put(&user_presets, slot, &p)) {
        app_say("PRESET QUEUE FULL", "STOP TO SAVE");
        return;
    }
    /* A slot may have been selected by several tracks. Overwriting it must not rename an old sound. */
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        if (preset_id[t] == (int)(PRESET_FACTORY + slot)) preset_id[t] = PRESET_CUSTOM;
    preset_id[track_sel] = (int8_t)(PRESET_FACTORY + slot);
    ui.preset_edited &= (uint8_t)~(1u << track_sel);
    preset_dirty = preset_write_req = 1;
    sound_gen++;                             /* (0.51: a step's sound may be this slot's) */
    ui.redraw = 1;
    app_say("PRESET QUEUED", seq.playing ? "STOP TO SAVE" : name);
    ui.place = (uint8_t)((ui.place + 1u) % preset_places());   /* (the next one offered: a new name each time) */
}

static void presets_poll(void)
{
    if (ui.preset_down && !ui.preset_shown && plat_ms() - ui.preset_at >= 300u) {
        ui.preset_shown = 1;
        ui.redraw = 1;
    }
    if (!preset_write_req || seq.playing || seq_starting() || ui.keys ||
        !synth_quiet(&synth) || grav_debug.active || bank_busy(&bank)) return;
    /* One sound per idle frame: recheck transport/voices before the next queued record. */
    if (preset_store_flush(&user_presets) < 0) {
        preset_write_req = 0;               /* retry only on the next explicit SAVE */
        app_say("PRESET FAILED", "TAP SAVE TO RETRY");
    } else if (!user_presets.n_pending) {
        preset_write_req = 0;
        preset_dirty = 0;
        app_say("PRESET SAVED", "");
    } else return;
    ui.redraw = 1;
}
