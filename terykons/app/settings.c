/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
#define APART __attribute__((noinline))      /* its own frame: not in its caller's all the while the caller runs */
/* The settings: the defaults, the record captured from the tracks and put back, older records brought up to
 * date, checked and loaded; and app_init, the app's start.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* --------------------------------------------------------------- settings --- */
static void drum_knobs_from(settings_t *s, uint32_t d)   /* a drum's TUNE and SHAPE from Plaits' HARMONICS */
{
    float shape[3];
    grav_drum_shape(s->drum_engine[d], (float)s->drum_osc[d][2] * 0.01f, shape);
    s->drum_tune[d] = 50;
    for (uint32_t i = 0; i < 3; i++)
        s->drum_shape[d][i] = (uint8_t)(shape[i] * 100.0f + 0.5f);
}

static void drum_defaults(settings_t *s)   /* the drum tracks' kit */
{
    for (uint32_t d = 0; d < SYNTH_D_TRACKS; d++) {
        s->drum_engine[d] = DRUM_ENGINE[d];
        for (uint32_t i = 0; i < 3; i++)
            s->drum_osc[d][i] = DRUM_OSC[d][i];
        drum_knobs_from(s, d);
        s->drum_osc[d][2] = DRUM_K3[d];      /* (0.61: BODY none, the hats CLEAN; the kit's HARMONICS above only its
                                              * SHAPE's start) */
    }
    s->drum_body = 1;
}

static void track_defaults(settings_t *s)   /* the tracks' sounds: S1 the record's one, the others their own */
{
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {
        s->trk_engine[t] = t ? TRACK_ENGINE[t] : s->engine_id;
        s->trk_osc[t][0] = t ? 65 : s->osc[0];
        s->trk_osc[t][1] = t ? 50 : s->osc[1];
        s->trk_osc[t][2] = t ? 75 : s->osc[2];
        s->trk_voices[t] = 1;
        s->trk_sus[t] = 0;                   /* (0.58: SUSTAIN 70, as before) */
    }
}

static void fx_defaults(settings_t *s)   /* the effect's knobs at rest, off */
{
    for (int i = 0; i < FX_N; ++i)
        s->fx[i] = FX_DEFAULT[i];
    s->fx_quality = GRAV_FX_DIGITAL;
    s->fx_layout = FX_LAYOUT;
    for (int i = 0; i < 2; ++i)
        s->fx_reserved[i] = 0;
}

static void midi_defaults(settings_t *s)    /* as before: S1..S4 on 1..4, D1..D4 on 5..8; any in; clock both */
{
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        s->midi_ch[t] = (uint8_t)(t + 1u);
    s->midi_in = MIDI_IN_SELECTED;
    s->midi_clock = CLOCK_BOTH;
    s->usb_audio = s->chord_12 = 0;
}

static void settings_defaults(void)
{
    perf_defaults(&set.performance);
    set.magic = SET_MAGIC;
    midi_defaults(&set);
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {   /* the mixer: every track through the effect at its full
                                              * level, none muted */
        set.send[t] = 100;
        set.vol[t] = 100;
        set.pan[t] = 50;
    }
    set.show = SHOW_30;
    memset(set.show_reserved, 0, sizeof set.show_reserved);
    set.cpu = 0;
    set.mute = 0;
    set.octave = 0;
    set.engine_id = 0;
    set.ble = 0;
    set.theme = 0;
    set.osc[0] = 65; set.osc[1] = 50; set.osc[2] = 75;
    set.mod[0] = 50; set.mod[1] = 0; set.mod[2] = 0;
    set.env[0] = 10; set.env[1] = 50; set.env[2] = 30;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {
        memcpy(set.trk_mod[t], MOD_DEFAULT, 3);
        memcpy(set.trk_env[t], ENV_DEFAULT, 3);
        set.trk_sus[t] = 0;                  /* (0.58: SUSTAIN 70, LIN) */
        set.trk_curve[t] = 0;
        memcpy(set.trk_flt[t], FLT_DEFAULT, PRESET_FLT_N);
        memset(set.trk_chr[t], 0, PRESET_CHR_N);   /* (0.71: no CHARACTER, no SUB) */
    }
    set.trk_range = 0;                       /* (0.59: LONG) */
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        set.mix_flt[t] = MIX_FLT_OFF;
        set.mix_res[t] = MIX_RES_DEFAULT;
    }
    set.voices = VOICES_DEFAULT;
    set.velocity_off = 0;
    set.sky = SKY_NIGHT;
    fx_defaults(&set);
    track_defaults(&set);
    drum_defaults(&set);
    set.bpm = 120;
    set.pattern = 0;
    set.metro = METRO_REC;
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) grav_controls_init(&set.controls[t]);
}

/* (1.4) where the settings record keeps the master bus's knob i (state.c) */
static uint8_t *bus_place(settings_t *s, uint32_t i)
{
    return i < 3u ? &s->osc[i] : i < 6u ? &s->mod[i - 3u] : &s->env[i - 6u];
}
_Static_assert(BUS_COUNT <= 9, "the master bus fits osc[], mod[] and env[]");

/* a track's sound into a settings record; S1's engine where older readers look too */
static void settings_sound(settings_t *s, uint32_t t, const own_snd_t *k)
{
    s->controls[t] = k->controls;
    if (SYNTH_IS_DRUM(t)) {
        const uint32_t d = t - SYNTH_S_TRACKS;
        s->drum_engine[d] = k->engine;
        memcpy(s->drum_osc[d], k->osc, 3);
        s->drum_tune[d] = k->lfo[0];
        memcpy(s->drum_shape[d], k->env, 3);
        return;
    }
    s->trk_engine[t] = k->engine;
    memcpy(s->trk_osc[t], k->osc, 3);
    memcpy(s->trk_mod[t], k->lfo, 3);
    memcpy(s->trk_env[t], k->env, 3);
    s->trk_sus[t] = (uint8_t)(k->env[PRESET_ENV_SUSTAIN] + 1u);   /* (0.58) */
    s->trk_curve[t] = k->env[PRESET_ENV_CURVE];
    s->trk_range = (uint8_t)((s->trk_range & ~(1u << t)) | (k->env[PRESET_ENV_RANGE] ? 1u << t : 0u));   /* (0.59) */
    memcpy(s->trk_flt[t], k->flt, PRESET_FLT_N);
    s->trk_vel[t] = k->vel;                  /* (0.62) */
    memcpy(s->trk_chr[t], k->chr, PRESET_CHR_N);   /* (0.71) */
    if (t)
        return;
    s->engine_id = k->engine;                /* (and its knobs, LFO, envelope until 1.3: the master bus's place now) */
}

/* the knobs' parameters as they are now, into the settings record; the effect and the tempo the song's (1.3) */
static void settings_capture(void)
{
    set.trk_range &= (uint8_t)((1u << SYNTH_S_TRACKS) - 1u);
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        own_snd_t k;
        pown_snd_get(t, &k);
        settings_sound(&set, t, &k);
    }
    for (int i = 0; i < FX_N; ++i)
        set.fx[i] = (uint8_t)(pown.fx_on ? pown.fx[i] : fx_params[i]);
    set.fx_quality = (uint8_t)(pown.fx_on ? pown.fx[FX_N] : fx_quality);
    /* Four reserved bytes keep the settings layout and the pattern FX independent. */
    uint8_t master[OWN_MASTER_N];            /* (1.7: the song's, while the pattern has its own) */
    pown_master_get(master);
    if (pown.on & OWN_MASTER)
        memcpy(master, pown.song.master, sizeof master);
    set.fx_reserved[0] = master[0];
    set.fx_reserved[1] = master[1];
    set.show_reserved[0] = master[2];
    set.show_reserved[1] = 0x66u;
    set.bpm = (uint16_t)seq_song_bpm(&seq);
    set.pattern = seq.pattern;
    set.chain_n = chain.n >= 2u ? chain.n : 0u;   /* (0.77) the chain */
    memset(set.chain_at, 0, sizeof set.chain_at);
    memcpy(set.chain_at, chain.at, set.chain_n);
    memset(set.chain_reserved, 0, sizeof set.chain_reserved);
    set.env[2] = 0;
    for (uint32_t i = 0; i < BUS_COUNT; i++)   /* (1.4) the master bus */
        *bus_place(&set, i) = master[3u + i];
    set.chain_reserved[0] = BUS_SAVED;
    set.chain_reserved[1] = BUS_GAIN_SAVED;
}

/* (1.3) the record to save: set, or, while the pattern playing has sounds or a mixer of its own, a copy of it (in
 * pown.buf: not while that goes into the flash, pown_saving) with the song's; (1.6.1) while a song plays, its mutes over
 * the mixer's, a copy with the mixer's */
static const settings_t *settings_rec(void)
{
    settings_t *const s = &pown.buf.s;
    if (pown.on || pown.due || song.on) {      /* (a tail may still hold the pattern's before: not the song's) */
        pown_buf_take();
        uint32_t f = plat_lock();
        pown_settle();
        plat_unlock(f);
    }
    settings_capture();
    if (!pown.on && !song.on)
        return &set;
    *s = set;
    if (song.on)
        s->mute = song.mute;
    if (pown.on & OWN_SOUND) {
        memcpy(s->trk_voices, pown.song.voices, sizeof s->trk_voices);
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            settings_sound(s, t, &pown.song.snd[t]);
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS && (pown.on & OWN_MIX); t++)
        pown_mix_put(s, &pown.song, t);
    return s;
}

/* the settings record's sizes, as each version saved it (an older one is brought up to date as it loads) */
static int set_size_known(int n)
{
    return n == SET_SIZE_012 || n == SET_SIZE_013 || n == SET_SIZE_016 || n == SET_SIZE_017 || n == SET_SIZE_018 ||
           n == SET_SIZE_021 || n == SET_SIZE_025 || n == SET_SIZE_026 || n == SET_SIZE_036 ||
           n == SET_SIZE_037 || n == SET_SIZE_042 || n == SET_SIZE_043 || n == SET_SIZE_051 || n == SET_SIZE_061 ||
           n == SET_SIZE_070 || n == SET_SIZE_076 || n == 1600 || n == (int)sizeof(settings_t);
}

/* a record an older version saved (loaded: its size): what it lacks at its defaults */
static void settings_upgrade(settings_t *s, int loaded)
{
    if (loaded <= 1600) perf_defaults(&s->performance);
    if (loaded <= SET_SIZE_043) s->show_reserved[1] = 0;
    {                                        /* (0.77) the chain: none before, none if not sound */
        int ok = loaded > SET_SIZE_076 && s->chain_n >= 2u && s->chain_n <= CHAIN_MAX;
        for (uint32_t i = 0; ok && i < s->chain_n; i++)
            ok = s->chain_at[i] < BANK_PATTERNS;
        if (!ok)
            s->chain_n = 0;
    }
    if (loaded <= SET_SIZE_021)              /* (before 0.22: no 6-op FM controls) */
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++) grav_controls_init(&s->controls[t]);
    if (loaded == SET_SIZE_012)              /* (before 0.13, before the effect: its knobs at rest) */
        fx_defaults(s);
    if (s->fx_layout != FX_LAYOUT) {         /* (before 0.32, Beads' knobs: its REVERB HALL's AMOUNT, the rest at
                                              * rest, QUALITY kept) */
        const uint8_t reverb = s->fx[FX_OLD_REVERB], quality = s->fx_quality;
        fx_defaults(s);
        s->fx[FX_HALL] = reverb;
        s->fx_quality = quality;
    }
    if (loaded <= SET_SIZE_013)              /* (before 0.16, one sound: S1's, the other tracks their own) */
        track_defaults(s);
    if (loaded <= SET_SIZE_016)              /* (before 0.17: the drums' kit as it comes) */
        drum_defaults(s);
    if (loaded <= SET_SIZE_017) {            /* (before 0.18: the tempo the pattern's, on pattern 1) */
        s->bpm = 120;
        s->pattern = 0;
        s->metro = METRO_REC;
    }
    if (loaded > SET_SIZE_016 && loaded <= SET_SIZE_018)   /* (0.17, 0.18: TUNE as the note, SHAPE from HARMONICS;
                                              * 0.63: not the kit drum_defaults has just set, its third knob
                                              * BODY and CLEAN since 0.61, no longer the HARMONICS its SHAPE is
                                              * made from: the kick's PUNCH and SWEEP came out 0, the hats' NOISE 100) */
        for (uint32_t d = 0; d < SYNTH_D_TRACKS; d++)
            drum_knobs_from(s, d);
    if (loaded <= SET_SIZE_025) {            /* (before 0.26: no mixer; every track sent whole, none muted) */
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            s->send[t] = 100;
        s->mute = 0;
    }
    if (loaded <= SET_SIZE_026)              /* (before 0.27: no faders; each at 100) */
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            s->vol[t] = 100;
    if (loaded <= SET_SIZE_036)              /* (before 0.37: one LFO and envelope for all: each track takes them) */
        for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {
            memcpy(s->trk_mod[t], s->mod, 3);
            memcpy(s->trk_env[t], s->env, 3);
        }
    if (loaded <= SET_SIZE_037)              /* (before 0.39: MIDI as it was, the tracks on 1..8) */
        midi_defaults(s);
    if (s->usb_audio > 1u)
        s->usb_audio = 0;
    if (loaded <= SET_SIZE_042)              /* (before 0.43: no pans; each in the centre) */
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            s->pan[t] = 50;
    if (loaded <= SET_SIZE_043 || s->show >= SHOW_N)   /* (before 0.44: no show; 30 S) */
        s->show = SHOW_30;
    if (loaded <= SET_SIZE_043 || s->cpu > 1u)
        s->cpu = 0;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {   /* (0.58: before, SUSTAIN 70 and LIN: 0, reserved) */
        if (s->trk_sus[t] > 101u)
            s->trk_sus[t] = 0;
        if (s->trk_curve[t] >= PRESET_CURVES)
            s->trk_curve[t] = 0;
    }
    s->trk_range &= (uint8_t)((1u << SYNTH_S_TRACKS) - 1u);   /* (0.59: before, LONG: 0, reserved) */
    if (s->drum_body != 1u) {                /* (0.61: before, the drums' HARMONICS, unread: BODY none) */
        for (uint32_t d = 0; d < SYNTH_D_TRACKS; d++)
            s->drum_osc[d][2] = 0;
        s->drum_body = 1;
    }
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {   /* (0.52: before, no filter: each open) */
        int bad = loaded <= SET_SIZE_051 || s->trk_flt[t][PRESET_FLT_TYPE] >= PRESET_FLT_TYPES;
        for (uint32_t i = 0; i < PRESET_FLT_N; i++)
            bad |= s->trk_flt[t][i] > 100u;
        if (bad)
            memcpy(s->trk_flt[t], FLT_DEFAULT, PRESET_FLT_N);
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)   /* (0.52: before, no mixer's filter: off) */
        if (loaded <= SET_SIZE_051 || s->mix_flt[t] > 100u || s->mix_res[t] > 100u) {
            s->mix_flt[t] = MIX_FLT_OFF;
            s->mix_res[t] = MIX_RES_DEFAULT;
        }
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {   /* (0.62: before, no VEL, no WIDTH) */
        if (loaded <= SET_SIZE_061 || s->trk_vel[t] > PRESET_VEL_MAX)
            s->trk_vel[t] = 0;
        if (loaded <= SET_SIZE_061 || s->width[t] > 100u)
            s->width[t] = 0;
        if (loaded <= SET_SIZE_070 || !chr_ok(s->trk_chr[t]))   /* (0.71: before, no CHARACTER, no SUB) */
            memset(s->trk_chr[t], 0, PRESET_CHR_N);
    }
    if (s->theme > NPALETTES)                /* (a byte reserved before 0.25.1) */
        s->theme = 0;
    if (s->sky != SKY_DAY)                   /* (a byte reserved before 0.29; 0.29..0.30.1 kept DAY, their default, as
                                              * 0: NIGHT now, as it comes; 0.46: OFF gone, NIGHT) */
        s->sky = SKY_NIGHT;
    if (s->metro > METRO_COUNT)              /* (a byte reserved before 0.24) */
        s->metro = METRO_REC;
    if (s->scale >= 12u * SCALES)            /* (1.12: bytes reserved before: OFF) */
        s->scale = 0;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        if ((*chord_byte(s, t) >> (4u * (t & 1u)) & 15u) >= CH_N)
            *chord_byte(s, t) = 0;
}

static int percent_ok(const uint8_t *v, uint32_t n)   /* every one 0..100 */
{
    for (uint32_t i = 0; i < n; i++)
        if (v[i] > 100u)
            return 0;
    return 1;
}

/* every value of a record (brought up to date) in its range: else none of it is taken */
static int settings_valid(const settings_t *s, int loaded)
{
    if (!perf_valid(&s->performance)) return 0;
    uint32_t voices = 0;
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        const uint32_t engine = t < SYNTH_S_TRACKS ? s->trk_engine[t] : s->drum_engine[t - SYNTH_S_TRACKS];
        if ((loaded >= SET_SIZE_025 && !grav_controls_valid(engine, &s->controls[t])) || s->send[t] > 100u ||
            s->vol[t] > 100u)
            return 0;
    }
    if (s->bpm < SEQ_BPM_MIN || s->bpm > SEQ_BPM_MAX || s->pattern >= BANK_PATTERNS)
        return 0;
    for (uint32_t d = 0; d < SYNTH_D_TRACKS; d++)
        if (s->drum_tune[d] > 100u || !percent_ok(s->drum_shape[d], 3) || !grav_engine_is_drum(s->drum_engine[d]) ||
            !percent_ok(s->drum_osc[d], 3))
            return 0;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {
        voices += s->trk_voices[t];
        if (s->trk_engine[t] >= GRAV_ENGINE_COUNT || s->trk_voices[t] > 4u || !percent_ok(s->trk_osc[t], 3) ||
            !percent_ok(s->trk_mod[t], 2) || s->trk_mod[t][2] > 101u ||   /* (0.52: LFO DEST 101, CUTOFF) */
            !percent_ok(s->trk_env[t], 3))
            return 0;
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        if (s->midi_ch[t] > 16u || s->pan[t] > 100u)
            return 0;
    if (s->midi_in > MIDI_IN_CHANNELS || s->midi_clock > CLOCK_BOTH)
        return 0;
    return voices <= SYNTH_POLY_VOICES && percent_ok(s->osc, 3) && percent_ok(s->mod, 2) && s->mod[2] <= 101u &&
           percent_ok(s->env, 3) &&
           percent_ok(s->fx, FX_N) && s->fx[FX_ECHO_TIME] < GRAV_ECHO_TIMES && s->voices <= SYNTH_POLY_VOICES &&
           s->velocity_off <= 1u && s->fx_quality < GRAV_FX_QUALITIES;
}

/* the settings saved (loaded: the record's size, 0 if none), into set if they are sound; 0.11's and 0.12's first
 * records: their octave and engine. 1 if the tempo is still the pattern's (before 0.18) */
static APART int settings_load(int *loaded)
{
    settings_t s = {0};
    *loaded = plat_store_load(OBJ_SETTINGS, &s, sizeof s);
    settings_defaults();
    set_dirty = 0;
    if (s.octave < -2 || s.octave > 2)
        return 1;
    if (set_size_known(*loaded) && s.magic == SET_MAGIC && s.engine_id < GRAV_ENGINE_COUNT) {
        settings_upgrade(&s, *loaded);
        if (!settings_valid(&s, *loaded))
            return 1;
        set = s;
        if (set.voices == 0)                 /* (saved before 0.12, the byte reserved: the default) */
            set.voices = VOICES_DEFAULT;
        return *loaded <= SET_SIZE_017;
    }
    if (*loaded == 8 && (s.magic == PREV_SET_MAGIC || s.magic == OLD_SET_MAGIC) && s.engine_id <= 2u) {
        set.octave = s.octave;
        set.engine_id = set.trk_engine[0] = s.magic == PREV_SET_MAGIC ? s.engine_id : s.engine_id == 2u ? 1u : 0u;
        set_dirty = 1;
    }
    return 1;
}

/* The older formats' readers, each a function of its own: inlined, their buffers were all on the stack at once under
 * app_init, 5.4 KB, the main loop's deepest path by 2.9 KB */
static APART int pattern_import(int tempo_old, int loaded)   /* no pattern in the bank; what is loaded then */
{
    if (bank_count(&bank, BANK_LIVE) == (bank_pattern(&bank, BANK_CLIP) ? 1u : 0u)) {   /* (the copy is no pattern) */ /* none yet: 0.17's pattern and before (OBJ_SEQ, OBJ_DRUMS) is pattern 1 */
        union { seq_record_t r; seq_pattern_v1_t v1; seq_drum_record_t d; } rec;
        const int n = plat_store_load(OBJ_SEQ, &rec, sizeof rec);
        int found = 0;
        if (n == (int)sizeof rec.r)
            found = seq_from_record(&rec.r, &seq.pat);
        else if (n == (int)sizeof rec.v1)
            found = seq_from_v1(&rec.v1, &seq.pat);
        if (plat_store_load(OBJ_DRUMS, &rec, sizeof rec) == (int)sizeof rec.d)
            found |= seq_from_drum_record(&rec.d, &seq.pat);
        if (found) {
            if (tempo_old)
                seq.bpm = set.bpm = seq.pat.bpm;
            if (bank_begin(&bank, 0) == 0)
                while (bank_step(&bank, &seq.pat, BANK_SLOT / BANK_PAGE) == 0)
                    ;
            set.pattern = 0;
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0)   /* (the tempo with it, at once) */
                loaded = (int)sizeof set;
        } else if (loaded <= 0 && demos_new && factory_music()) {   /* (0.57) a new FM-1, no settings saved yet: the demos in 1..6, and
                                              * the settings saved (not new from now on, its patterns cleared or not) */
            for (uint32_t d = 0; d < DEMOS && undo_room(); d++) {
                if (factory_unpack(d, &undo_pat, (uint8_t *)&undo_own, sizeof undo_own, 0, 0) &&
                    bank_begin(&bank, d) == 0) {   /* (every stale slot erased above: room for them) */
                    bank_with(&bank, &undo_own, sizeof undo_own);
                    while (bank_step(&bank, &undo_pat, BANK_SLOT / BANK_PAGE) == 0)
                        ;
                }
            }
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0)
                loaded = (int)sizeof set;
        }
    }
    return loaded;
}

static APART void presets_import(void)   /* 0.21 bank remains intact; interrupted imports resume at the next boot, before
                                          * audio starts. */
{
    uint8_t legacy[1296] __attribute__((aligned(4)));
    const int size = plat_store_load(OBJ_PRESETS, legacy, sizeof legacy);
    preset_import_failed = size > 0 && preset_store_import_021(&user_presets, legacy, (uint32_t)size) < 0;
}

void app_init(void)
{
    beside_init();
    memset(&perf, 0, sizeof perf);
    perf.knob[1] = 50;
    memset(&pown, 0, sizeof pown);
    if (undo_room())
        undo_own.parts = undo_own.more = 0;
    synth_init(&synth);
    synth_event_queue_init(&synth_queue);
    grav_engine_init(&grav_engine);
    int loaded;
    perf_kept_on = perf_ready = 0;
    const int tempo_old = settings_load(&loaded);
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        for (uint32_t i = 0; i < 3; i++)
            osc_params[t][i] = t < SYNTH_S_TRACKS ? set.trk_osc[t][i] : set.drum_osc[t - SYNTH_S_TRACKS][i];
    for (uint32_t d = 0; d < SYNTH_D_TRACKS; d++) {
        drum_tune[d] = set.drum_tune[d];
        for (uint32_t i = 0; i < 3; i++)
            drum_shape[d][i] = set.drum_shape[d][i];
    }

    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {   /* each track's LFO and envelope */
        for (uint32_t i = 0; i < 3; i++) {
            trk_mod[t][i] = set.trk_mod[t][i];
            trk_env[t][i] = set.trk_env[t][i];
        }
        trk_env[t][PRESET_ENV_SUSTAIN] = set.trk_sus[t] ? set.trk_sus[t] - 1 : (int32_t)PRESET_SUSTAIN_DEFAULT;
        trk_env[t][PRESET_ENV_CURVE] = set.trk_curve[t];
        trk_env[t][PRESET_ENV_RANGE] = (set.trk_range >> t) & 1u;   /* (0.59) */
        for (uint32_t i = 0; i < PRESET_FLT_N; i++)   /* and its filter */
            trk_flt[t][i] = set.trk_flt[t][i];
        trk_vel[t] = set.trk_vel[t];         /* (0.62) */
        for (uint32_t i = 0; i < PRESET_CHR_N; i++)   /* (0.71) its CHARACTER and SUB */
            trk_chr[t][i] = set.trk_chr[t][i];
        lfo_init(&trk_lfo[t], 44100.0f);
    }
    for (int i = 0; i < FX_N; ++i)
        fx_params[i] = set.fx[i];
    fx_quality = set.fx_quality;
    const int color_saved = set.show_reserved[1] == 0x66u && percent_ok(set.fx_reserved, 2) &&
                            set.show_reserved[0] <= 100u;
    master_color[0] = color_saved ? set.fx_reserved[0] : 0;
    master_color[1] = color_saved ? set.fx_reserved[1] : 40;
    master_color[2] = color_saved ? set.show_reserved[0] : 75;
    static const uint8_t BUS_REST[BUS_COUNT] = BUS_DEFAULT;   /* (1.4: none saved before, off and flat) */
    uint8_t bus[BUS_COUNT];
    for (uint32_t i = 0; i < BUS_COUNT; i++)
        bus[i] = *bus_place(&set, i);
    if (set.chain_reserved[1] != BUS_GAIN_SAVED)   /* (1.4 .. 1.6: none) */
        bus[BUS_GAIN] = 0;
    const int bus_saved = set.chain_reserved[0] == BUS_SAVED && bus_valid(bus);
    for (uint32_t i = 0; i < BUS_COUNT; i++)
        bus_knob[i] = bus_saved ? bus[i] : BUS_REST[i];
    synth_set_tracks(&synth, set.trk_voices);   /* (before the audio starts: no queue needed) */

    seq_init(&seq);
    seq.bpm = set.bpm;
    seq.mute = set.mute;                     /* the mixer's mutes */
    bank_init(&bank);                        /* the patterns; their stale copies erased now, before the sound */
    while (bank_tidy(&bank))
        ;
    copy_from = clip_from = -1;              /* (0.40: a copy kept, its number not) */
    copy_track = clip_track = -1;
    undo_of = -1;                            /* nothing to undo, no engine's controls kept, at power-on */
    undo_done = 0;
    undo_sound = 0;
    memset(&undo_song, 0, sizeof undo_song);
    memset(algo_kept, 0, sizeof algo_kept);
    loaded = pattern_import(tempo_old, loaded);
    used_seq = ~bank.seq;                    /* (patterns_used: read the bank afresh) */
    seq.pattern = set.pattern;               /* the pattern it was on */
    seq_load(&seq, bank_pattern(&bank, set.pattern));
    memset(&chain, 0, sizeof chain);         /* (0.77) the chain saved, on the pattern it was on (not in it: the
                                              * chain's first comes in when the pattern playing ends) */
    if (set.chain_n >= 2u) {
        chain.n = set.chain_n;
        memcpy(chain.at, set.chain_at, chain.n);
        chain.pos = -1;
        for (uint32_t i = 0; i < chain.n; i++)
            if (chain.at[i] == seq.pattern)
                chain.pos = (int8_t)i;
        chain.turns = seq.turns;
    }
    set_stored_sum = set_sum_of(&set);
    set_stored_any = loaded == 1600 || loaded == (int)sizeof set;   /* (an older record, or none: SAVE writes this one) */
    preset_store_init(&user_presets);
    song_init();                             /* (1.5) */
    link_init();                             /* (1.6) */
    presets_import();
    preset_dirty = user_presets.n_pending != 0;
    preset_write_req = 0;
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        preset_t p;
        preset_capture(t, &p);
        preset_id[t] = (int8_t)preset_match(&user_presets, &p);
    }
    {                                        /* (1.3) the pattern it was on: its own sounds and mixer over the song's */
        const own_rec_t *const r = pown_load(seq.pattern);
        pown_in(r, 0);
        pown.sum = pown.next_sum;
    }
#if FM1B_CPU2
    plat_cpu2_set(1);                     /* boot only, before audio/timers start */
#endif
}
