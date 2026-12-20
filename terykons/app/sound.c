/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* A track's sound as its pages show it (a step's own, or the track's), its preset's name, a preset applied, the
 * whole sound kept and put back (the browser's OCT-, HOME + SEQ's undo).
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* the sound the selected track's pages show: a step's held (its sound of its own), else the track's. Its knobs
 * shown as they are (its locks over them), its pages the tabs; turned, only a lock (LOCK: NOT ON THIS PAGE) */
static const step_sound_t *sound_shown(void)
{
    const uint32_t h = snd_heard[track_sel];
    return h && h != SND_OWN ? &step_sound[h - 1u] : 0;
}

static uint32_t engine_shown(void)
{
    const step_sound_t *o = sound_shown();
    return o ? o->engine : *track_engine(track_sel);
}

static const grav_controls_t *controls_shown(void)
{
    const step_sound_t *o = sound_shown();
    return o ? &o->controls : &set.controls[track_sel];
}

static uint32_t osc_shown(uint32_t i)        /* OSC's knob i (an FM engine's K3: its patch) */
{
    const step_sound_t *o = sound_shown();
    return o ? o->osc[i] : (uint32_t)osc_params[track_sel][i];
}

/* the sound page shown, in the sound shown's: a step's OSC and OUTPUT as the track's are; its own pages by their place
 * (past its last: none, its knobs --). EDIT goes on through the track's own pages */
static uint32_t sound_page_shown(void)
{
    const uint32_t p = ui.sound_page[track_sel];
    if (!sound_shown())
        return p;
    const uint32_t n = pages_shown(), own = n - (SYNTH_IS_DRUM(track_sel) ? 1u : 1u + FLT_PAGES);
    return p == 0u ? 0u : TAIL_BACK(active_page) ? n - TAIL_BACK(active_page) :   /* (0.52: its FILTER, FLT MOD
                                              * by theirs; 0.71 CHARACTER, SUB) */
           p < own ? p : n;
}

static const char *preset_label(uint32_t t)  /* a track's sound's name (0.27: whole, and * once it is changed) */
{
    static char b[PRESET_TITLE + 2];
    const char *n = preset_title(&user_presets, *track_engine(t), SYNTH_IS_DRUM(t), preset_id[t]);
    if (!n)
        return "CUSTOM";
    b[0] = 0;
    text_cat(b, n);
    if (ui.preset_edited >> t & 1u)
        text_cat(b, "*");
    return b;
}

/* a sound on track t: its engine (the render builds it anew in the track's voices, at the next block), its knobs and
 * controls; a drum track's TUNE and SHAPE too (shape: none on a synth track) */
static void track_mod_set(uint32_t t, const uint8_t *lfo, const uint8_t *env)   /* a synth track's LFO and
                                                                                 * envelope (PRESET_ENV_N) */
{
    if (SYNTH_IS_DRUM(t))
        return;
    for (uint32_t i = 0; i < 3; i++)
        trk_mod[t][i] = lfo[i];
    for (uint32_t i = 0; i < PRESET_ENV_N; i++)
        trk_env[t][i] = env[i];
}

static void track_flt_set(uint32_t t, const uint8_t *flt, uint32_t vel)   /* a synth track's filter (0.62: VEL) */
{
    if (SYNTH_IS_DRUM(t))
        return;
    for (uint32_t i = 0; i < PRESET_FLT_N; i++)
        trk_flt[t][i] = flt[i];
    trk_vel[t] = (int32_t)vel;
}

static void track_chr_set(uint32_t t, const uint8_t *chr)   /* (0.71) a synth track's CHARACTER and SUB */
{
    if (SYNTH_IS_DRUM(t))
        return;
    for (uint32_t i = 0; i < PRESET_CHR_N; i++)
        trk_chr[t][i] = chr[i];
}

static void track_sound_set(uint32_t t, uint32_t engine, const grav_controls_t *controls, const uint8_t *osc,
                            uint8_t tune, const uint8_t *shape)
{
    const uint32_t f = plat_lock();
    *track_engine(t) = (uint8_t)engine;
    set.controls[t] = *controls;
    sound_revision[t]++;
    for (uint32_t i = 0; i < 3; i++) osc_params[t][i] = osc[i];
    if (shape && SYNTH_IS_DRUM(t)) {
        const uint32_t d = t - SYNTH_S_TRACKS;
        drum_tune[d] = tune;
        for (uint32_t i = 0; i < 3; i++) drum_shape[d][i] = shape[i];
    }
    plat_unlock(f);
    sound_page_fit(t);                       /* (another engine: other pages, perhaps; 0.52: the same kind of page) */
}

/* a preset on a track: its engine (if another), its knobs; the sequencer, the mixer and the other tracks as
 * they were; nothing written to the flash */
static void preset_apply(uint32_t t, uint32_t engine, int id)
{
    preset_t p;
    if (!preset_get(&user_presets, engine, SYNTH_IS_DRUM(t), id, &p))
        return;
    track_sound_set(t, engine, &p.controls, p.osc, p.tune, p.drum ? p.shape : 0);
    if (!p.drum && p.mod_set == PRESET_MOD) {   /* its LFO and envelope (one saved before: the track's stay; 0.58 one
                                              * saved before it: SUSTAIN 70, LIN) */
        uint8_t env[PRESET_ENV_N];
        preset_env(&p, env);
        track_mod_set(t, p.lfo, env);
    }
    if (!p.drum) {                           /* its filter (one saved before: open, as it was made); (0.71) its
                                              * CHARACTER and SUB (one saved before: none) */
        track_flt_set(t, preset_filter(&p), preset_vel(&p));
        track_chr_set(t, preset_chr(&p));
    }
    preset_id[t] = (int8_t)id;
    ui.preset_edited &= (uint8_t)~(1u << t);
    set_dirty = 1;
    ui.splash_until = ui.tracks_until = ui.patterns_until = 0;
    app_say("PRESET", preset_title(&user_presets, engine, SYNTH_IS_DRUM(t), id));
    ui.redraw = 1;
}

/* a track's whole sound (its engine, knobs, LFO, envelope, filter, the preset it came from): the presets' browser's as
 * it opened (OCT-), and the one a preset replaced (HOME + SEQ) */
typedef struct {
    uint8_t track, engine, edited, osc[3], tune, shape[3], lfo[3], env[PRESET_ENV_N];
    uint8_t flt[PRESET_FLT_N], vel, chr[PRESET_CHR_N];
    int8_t id;
    grav_controls_t controls;
} track_sound_t;

static void sound_keep(uint32_t t, track_sound_t *k)
{
    const int drum = SYNTH_IS_DRUM(t);
    memset(k, 0, sizeof *k);
    k->track = (uint8_t)t;
    k->engine = *track_engine(t);
    k->id = (int8_t)preset_id[t];
    k->edited = ui.preset_edited >> t & 1u;
    k->controls = set.controls[t];
    for (uint32_t i = 0; i < 3; i++) k->osc[i] = (uint8_t)osc_params[t][i];
    for (uint32_t i = 0; i < 3 && !drum; i++)
        k->lfo[i] = (uint8_t)trk_mod[t][i];
    for (uint32_t i = 0; i < PRESET_ENV_N && !drum; i++)
        k->env[i] = (uint8_t)trk_env[t][i];
    for (uint32_t i = 0; i < PRESET_FLT_N && !drum; i++)
        k->flt[i] = (uint8_t)trk_flt[t][i];
    k->vel = drum ? 0u : (uint8_t)trk_vel[t];
    for (uint32_t i = 0; i < PRESET_CHR_N && !drum; i++)   /* (0.71) */
        k->chr[i] = (uint8_t)trk_chr[t][i];
    if (drum) {
        k->tune = drum_tune[t - SYNTH_S_TRACKS];
        for (uint32_t i = 0; i < 3; i++) k->shape[i] = drum_shape[t - SYNTH_S_TRACKS][i];
    }
}

static void sound_put(const track_sound_t *k)
{
    const uint32_t t = k->track;
    track_sound_set(t, k->engine, &k->controls, k->osc, k->tune, k->shape);
    track_mod_set(t, k->lfo, k->env);
    track_flt_set(t, k->flt, k->vel);
    track_chr_set(t, k->chr);
    preset_id[t] = k->id;
    ui.preset_edited = (uint8_t)((ui.preset_edited & ~(1u << t)) | (uint32_t)k->edited << t);
}

static track_sound_t undo_snd;               /* the sound the presets' browser replaced last (HOME + SEQ: back) */
static void undo_keep(void);
