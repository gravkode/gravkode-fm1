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

/* a sound on track t, all of it at once (1.16: in one piece; a block could play the new engine with the filter before
 * it): the render builds its engine anew in the track's voices, at the next block */
static void sound_set(uint32_t t, const own_snd_t *k)
{
    const uint32_t f = plat_lock();
    pown_snd_put(t, k);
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
    own_snd_t k;
    pown_snd_get(t, &k);
    k.engine = (uint8_t)engine;
    k.controls = p.controls;
    memcpy(k.osc, p.osc, sizeof k.osc);
    if (p.drum) {
        k.lfo[0] = p.tune;
        memcpy(k.env, p.shape, sizeof p.shape);
    } else {
        if (p.mod_set == PRESET_MOD) {       /* its LFO and envelope (one saved before: the track's stay; 0.58 one saved
                                              * before it: SUSTAIN 70, LIN) */
            memcpy(k.lfo, p.lfo, sizeof k.lfo);
            preset_env(&p, k.env);
        }                                    /* its filter (one saved before: open, as it was made); (0.71) its
                                              * CHARACTER and SUB (one saved before: none) */
        memcpy(k.flt, preset_filter(&p), sizeof k.flt);
        k.vel = (uint8_t)preset_vel(&p);
        memcpy(k.chr, preset_chr(&p), sizeof k.chr);
    }
    sound_set(t, &k);
    preset_id[t] = (int8_t)id;
    ui.preset_edited &= (uint8_t)~(1u << t);
    set_dirty = 1;
    ui.splash_until = ui.tracks_until = ui.patterns_until = 0;
    app_say("PRESET", preset_title(&user_presets, engine, SYNTH_IS_DRUM(t), id));
    ui.redraw = 1;
}

/* a track's whole sound and the preset it came from: the one the presets' browser replaced (HOME + SEQ) */
typedef struct {
    uint8_t track, edited;
    int8_t id;
    own_snd_t snd;
} track_sound_t;

static void sound_keep(uint32_t t, track_sound_t *k)
{
    k->track = (uint8_t)t;
    k->id = (int8_t)preset_id[t];
    k->edited = ui.preset_edited >> t & 1u;
    pown_snd_get(t, &k->snd);
}

static void sound_put(const track_sound_t *k)
{
    const uint32_t t = k->track;
    sound_set(t, &k->snd);
    preset_id[t] = k->id;
    ui.preset_edited = (uint8_t)((ui.preset_edited & ~(1u << t)) | (uint32_t)k->edited << t);
}

static track_sound_t undo_snd CACHE_RAM;     /* the sound the presets' browser replaced last (HOME + SEQ: back) */
static void undo_keep(void);
