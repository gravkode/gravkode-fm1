/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The voices: the events from the main loop to the audio interrupt, a track's engine, its sound captured for a
 * preset, a step's own sound and the locks looked up.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* ----------------------------------------------------------------- voices --- */
/* the voices (MONO or POLY, synth/synth.h); the main loop and MIDI in set them, the audio interrupt plays them */
static synth_t synth;
static synth_event_queue_t synth_queue;
static volatile uint32_t synth_queue_overflows;
static volatile uint32_t synth_emergency_panic;
static uint32_t synth_emergency_panic_seen;
static volatile uint32_t synth_audio_mute;
static volatile uint32_t synth_ota_mute;

static void queue_key_event(synth_event_type_t type, int32_t note, uint32_t velocity, uint32_t track)
{
    synth_event_t event = {type, note, velocity, track};
    if (!synth_event_queue_push(&synth_queue, &event)) {
        synth_queue_overflows++;
        synth_emergency_panic++;
    }
}

static grav_engine_t grav_engine;

/* the sequencer (seq/seq.h): its pattern edited here, played in the audio interrupt */
static seq_t seq;
#define TRK (seq.pat.track[track_sel])  /* the selected track's steps and length */
static uint8_t seq_midi_sent[SYNTH_TRACKS][16];   /* each track's notes whose note-on went out: note-offs owed */
static uint8_t seq_midi_ch[SYNTH_TRACKS] = {0, 1, 2, 3, 4, 5, 6, 7};   /* the channel they went out on (0xFF:
                                                                         * none, the track OFF) */
static uint32_t seq_midi_owed;

/* the effect (0.32: HALL, TAPE, ECHO): its knobs (FX_*) and QUALITY; the audio interrupt reads them */
static volatile uint8_t sound_revision[SYNTH_TRACKS];
static volatile int32_t fx_params[FX_N];
static volatile int32_t master_color[3]; /* drive, warmth, parallel mix */
static volatile uint8_t bus_knob[BUS_COUNT];   /* (1.4) GLUE's and EQ's (dsp/bus.h) */
static volatile int32_t fx_quality;      /* GRAV_FX_* */
static const char *const QUALITY_NAME[GRAV_FX_QUALITIES] = {"DIGITAL", "VINTAGE", "CLEAN TAPE", "DIRTY TAPE"};

/* Plaits' three knobs (OSC), each track's: 0..100% */
static volatile int32_t osc_params[SYNTH_TRACKS][3];
static volatile int32_t drum_tune[SYNTH_D_TRACKS];          /* the drums' TUNE (50: the note; a half semitone each) */
static volatile int32_t drum_shape[SYNTH_D_TRACKS][3];      /* and SHAPE's knobs (dsp/grav_drums.h), 0..100 */
static volatile uint8_t track_sel;       /* the track selected (SELECT): the keys, MIDI in and the pages play it */
/* each synth track's LFO and envelope, part of its sound (its preset's): MOD's LFO RATE, LFO DEPTH, LFO DEST
 * and ENV's ATTACK, DECAY, RELEASE, 0..100 (DEST a third of the knob each), 0.58 ENV 2's SUSTAIN (0..100) and CURVE
 * (0 LIN, 1 EXP): PRESET_ENV_*. Until 0.36 one of each for every track. The drum tracks have none: their drums
 * envelope themselves */
static volatile int32_t trk_mod[SYNTH_S_TRACKS][3];
static volatile int32_t trk_env[SYNTH_S_TRACKS][PRESET_ENV_N];
static volatile int32_t trk_flt[SYNTH_S_TRACKS][PRESET_FLT_N];   /* each synth track's filter: FILTER's
                                                                 * CUTOFF, RESONANCE, TYPE; FLT MOD's ENV AMT, KEY
                                                                 * TRACK (presets.h's PRESET_FLT_*) */
static volatile int32_t trk_vel[SYNTH_S_TRACKS];   /* (0.62) its FLT MOD's VEL: velocity on its cutoff (0 none) */
static volatile int32_t trk_chr[SYNTH_S_TRACKS][PRESET_CHR_N];   /* (0.71) its CHARACTER's DRIVE, TYPE, DRIFT and
                                                                 * SUB's LEVEL, WAVE, OCTAVE (PRESET_CHR_*; 0: none) */
static const char *const CHR_TYPE_NAME[PRESET_CHR_TYPES] = {"WARM", "TUBE", "TAPE", "DIRTY"};
static const char *const SUB_WAVE_NAME[PRESET_SUB_WAVES] = {"SINE", "TRIANGLE", "SQUARE"};
static const char *const SUB_OCT_NAME[PRESET_SUB_OCTS] = {"-1", "-2"};
static int chr_ok(const uint8_t *c)          /* a CHARACTER and SUB as a sound keeps them, each in its range */
{
    for (uint32_t i = 0; i < PRESET_CHR_N; i++)
        if (c[i] > 100u) return 0;
    return c[PRESET_CHR_TYPE] < PRESET_CHR_TYPES && c[PRESET_CHR_WAVE] < PRESET_SUB_WAVES &&
           c[PRESET_CHR_OCT] < PRESET_SUB_OCTS && c[PRESET_CHR_UNISON] < PRESET_UNISONS &&
           c[PRESET_CHR_MODEL] < PRESET_FLT_MODELS;   /* (0.72) */
}
static const uint8_t FLT_DEFAULT[PRESET_FLT_N] = PRESET_FLT_DEFAULT;   /* (open: no filter, as before) */
/* (0.72) FILTER's TYPE as its knob and a step's lock have it: the SVF's LP, BP, HP, then the models LADDER, ACID, DIRTY
 * (each an LP: kept as TYPE LP and the sound's chr[] MODEL, as a Terykons before reads a filter) */
static const char *const FLT_TYPE_NAME[FLT_KNOB_TYPES] = {"LP", "BP", "HP", "LADDER", "ACID", "DIRTY"};
static inline __attribute__((always_inline)) int32_t flt_knob(int32_t type, int32_t model)
{
    return model > 0 ? (int32_t)PRESET_FLT_TYPES - 1 + model : type;
}
static void flt_knob_set(uint32_t s, int32_t k)   /* synth track s's TYPE and MODEL from the knob's k */
{
    trk_flt[s][PRESET_FLT_TYPE] = k < (int32_t)PRESET_FLT_TYPES ? k : 0;
    trk_chr[s][PRESET_CHR_MODEL] = k < (int32_t)PRESET_FLT_TYPES ? 0 : k - ((int32_t)PRESET_FLT_TYPES - 1);
}
static const uint8_t MOD_DEFAULT[3] = PRESET_LFO_DEFAULT, ENV_DEFAULT[PRESET_ENV_N] = PRESET_ENV_DEFAULT;
static const char *const CURVE_NAME[PRESET_CURVES] = {"LIN", "EXP"};
static const char *const RANGE_NAME[PRESET_RANGES] = {"LONG", "SHORT"};   /* (0.59) */
/* (0.59) an envelope's time (ENV's knob i: ATTACK, DECAY 20 ms a step, RELEASE 40; SHORT a tenth), in ms */
static uint32_t env_ms(uint32_t i, uint32_t value, uint32_t short_range)
{
    return value * (i == 2u ? 40u : 20u) / (short_range ? 10u : 1u);
}
static lfo_t trk_lfo[SYNTH_S_TRACKS];
static volatile int32_t no_param;            /* (MOD's and ENV's knobs on a drum track: nothing) */
static preset_bank_t user_presets;
static int8_t preset_id[SYNTH_TRACKS];
static uint8_t preset_dirty, preset_write_req;
static uint8_t preset_import_failed;
_Static_assert(sizeof(settings_t) <= PLAT_STORE_MAX, "extended settings fit their existing store object");
static const char *const TRACK_NAME[SYNTH_TRACKS] = {"S1", "S2", "S3", "S4", "D1", "D2", "D3", "D4"};

static inline __attribute__((always_inline)) uint8_t *track_engine(uint32_t t)   /* a track's engine, where the settings keep it */
{
    return t < SYNTH_S_TRACKS ? &set.trk_engine[t] : &set.drum_engine[(t - SYNTH_S_TRACKS) % SYNTH_D_TRACKS];
}

static void preset_capture(uint32_t t, preset_t *p)
{
    memset(p, 0, sizeof *p);
    p->engine = *track_engine(t);
    p->drum = SYNTH_IS_DRUM(t);
    p->tune = 50;
    p->controls = set.controls[t];
    for (uint32_t i = 0; i < 3; i++) p->osc[i] = (uint8_t)osc_params[t][i];
    if (p->drum) {
        const uint32_t d = t - SYNTH_S_TRACKS;
        p->tune = (uint8_t)drum_tune[d];   /* (osc[2]: 0.61 BODY, CLEAN; 0 before, unused) */
        for (uint32_t i = 0; i < 3; i++) p->shape[i] = (uint8_t)drum_shape[d][i];
    } else {                                 /* its LFO and envelope */
        uint8_t env[PRESET_ENV_N];
        p->mod_set = PRESET_MOD;
        for (uint32_t i = 0; i < 3; i++)
            p->lfo[i] = (uint8_t)trk_mod[t][i];
        for (uint32_t i = 0; i < PRESET_ENV_N; i++)
            env[i] = (uint8_t)trk_env[t][i];
        preset_env_put(p, env);
        p->flt_set = PRESET_FLT;             /* and its filter (0.62: its VEL too) */
        for (uint32_t i = 0; i < PRESET_FLT_N; i++)
            p->flt[i] = (uint8_t)trk_flt[t][i];
        preset_vel_put(p, (uint32_t)trk_vel[t]);
        p->chr_set = PRESET_CHR;             /* (0.71) and its CHARACTER and SUB */
        for (uint32_t i = 0; i < PRESET_CHR_N; i++)
            p->chr[i] = (uint8_t)trk_chr[t][i];
    }
}

static const char *const LFO_DEST_NAME[4] = {"TIMBRE", "MORPH", "PITCH", "CUTOFF"};
/* Keep the saved 0..100 representation compatible with 0.14.0 and earlier; CUTOFF past it, 101 (an older
 * Terykons: PITCH) */
#define LFO_DEST_CUTOFF 3u
static inline __attribute__((always_inline)) uint32_t lfo_destination(int32_t value) { return value > 100 ? LFO_DEST_CUTOFF : (uint32_t)clamp(value / 34, 0, 2); }

static const char *const PARAM_NAME[PAGE_N][4] = {
    {"TIMBRE", "MORPH", "HARMONICS"},
    {"LFO RATE", "LFO DEPTH", "LFO DEST"},
    {"ATTACK", "DECAY", "RELEASE"},
    {"VOICES", "VELOCITY", "METRONOME", "QUANTIZE"},   /* (1.15: K4, GLO's tabs until then) */
    {"AMOUNT", "TIME", "TONE"},
    {"QUALITY", "DIFFUSE", "MOD"},
    {"AMOUNT", "TIME", "FEEDBACK"},
    {"", "", ""},
    {"TEMPO", "SWING", "LENGTH"},
    {"PUNCH", "SWEEP", "DRIVE"},
    [PAGE_SCREEN] = {"THEME", "SKY", ""},
    [PAGE_MIXER] = {"VOL", "SEND", "RETURN"},
    [PAGE_ARP] = {"MODE", "RATE", "OCTAVES"},
    [PAGE_ARP_2] = {"GATE", "HOLD", ""},
    [PAGE_TEMPO] = {"TEMPO", "SWING", "LENGTH"},
    [PAGE_MIDI] = {"CHANNEL", "IN", "CLOCK"},
    [PAGE_USB] = {"", "", ""},
    [PAGE_PAN] = {"PAN", "WIDTH", ""},
    [PAGE_FILTER] = {"CUTOFF", "RESONANCE", "TYPE"},
    [PAGE_FLT_MOD] = {"ENV AMT", "KEY TRACK", "VEL"},
    [PAGE_CHARACTER] = {"DRIVE", "TYPE", "DRIFT"},   /* (0.71) */
    [PAGE_SUB] = {"LEVEL", "WAVE", "OCTAVE"},
    [PAGE_UNISON] = {"UNISON", "DETUNE", "SPREAD"},   /* (0.72) */
    [PAGE_MIX_FLT] = {"FILTER", "RESONANCE", ""},
    [PAGE_DEMOS] = {"LOAD", "PICK", "UPDATE"},
    [PAGE_ENV_2] = {"SUSTAIN", "CURVE", "RANGE"},
    [PAGE_CLICK] = {"CLICK", "COLOR", ""},
    [PAGE_BLE] = {"BLUETOOTH", "", ""},
    [PAGE_SC] = {"SOURCE", "DEPTH", "THRESH", "RELEASE"},
    [PAGE_SC_TIME] = {"ATTACK", "RELEASE", "RATIO", "DEPTH"},
    [PAGE_MASTER] = {"DRIVE", "WARMTH", "MIX", "GAIN"},   /* (1.7: K4 GAIN, HALL until 1.6) */
    [PAGE_GLUE] = {"GLUE", "ATTACK", "RELEASE", "MIX"},   /* (1.4) */
    [PAGE_EQ] = {"LOW", "MID", "HIGH", "MID FREQ"},
    [PAGE_SONG] = {"PATTERN", "REPEAT", "AT END", "MOVE"},   /* (1.5) */
    [PAGE_LINK] = {"LINK", "OVER", ""},      /* (1.6) */
    [PAGE_BT_AUDIO] = {"BT AUDIO", "PICK", "CONNECT"},   /* (1.10) */
    [PAGE_KEYS] = {"ROOT", "SCALE", "CHORD"}   /* (1.12) */
};
static const char *const MIDI_IN_NAME[2] = {"SELECTED", "CHANNELS"};
static const char *const CLOCK_NAME[4] = {"OFF", "IN", "OUT", "IN+OUT"};

/* the arpeggiator: a synth track's, its settings its sound's (grav_controls_t.arp; 0 as sounds were before:
 * off). arp[0]: MODE (bits 0..2, SEQ_ARP_*), OCTAVES - 1 (bits 3..4), HOLD (bit 5); arp[1]: RATE, ECHO's note
 * values, its index + 1 (0: a 16th); arp[2]: GATE, 5..100 % of RATE (0: 50) */
static const char *const ARP_MODE_NAME[SEQ_ARP_MODES] = {"OFF", "UP", "DOWN", "UP-DOWN", "RANDOM", "AS PLAYED",
                                                         "CHORD"};
static const uint8_t ARP_TICKS[GRAV_ECHO_TIMES] = {3, 4, 6, 8, 9, 12, 16, 18, 24, 32, 36, 48};   /* (24 a quarter) */
#define ARP_RATE_16TH 2u
static uint32_t arp_c_mode(const grav_controls_t *c) { return c->arp[0] & 7u; }
static uint32_t arp_c_octaves(const grav_controls_t *c) { return 1u + (c->arp[0] >> 3 & 3u); }
static uint32_t arp_c_hold(const grav_controls_t *c) { return c->arp[0] >> 5 & 1u; }
static uint32_t arp_c_rate(const grav_controls_t *c) { return c->arp[1] ? c->arp[1] - 1u : ARP_RATE_16TH; }
static uint32_t arp_c_gate(const grav_controls_t *c) { return c->arp[2] ? c->arp[2] : 50u; }
static uint32_t arp_mode(uint32_t t) { return SYNTH_IS_DRUM(t) ? SEQ_ARP_OFF : arp_c_mode(&set.controls[t]); }
/* the track's arpeggiator; a drum track has none (seq.arp is the synth tracks'): one at rest. (Until 0.63 the ARP
 * pages read past the sequencer's end for a drum track: whatever lay there counted as its notes, the page drawn again
 * as that changed) */
static const seq_arp_t *arp_of(uint32_t t)
{
    static const seq_arp_t none;
    return SYNTH_IS_DRUM(t) ? &none : &seq.arp[t];
}
static uint32_t arp_octaves(uint32_t t) { return arp_c_octaves(&set.controls[t]); }
static uint32_t arp_hold(uint32_t t) { return arp_c_hold(&set.controls[t]); }
static uint32_t arp_rate(uint32_t t) { return arp_c_rate(&set.controls[t]); }
static uint32_t arp_gate(uint32_t t) { return arp_c_gate(&set.controls[t]); }

/* parameter locks: each track's knobs as its steps lock them (SEQ_EV_LOCK, in the audio interrupt: the step's
 * locks, or none, until the track's next), and as the steps held in step mode have them (the main loop: heard while
 * held, over the others), over the track's own */
static struct {
    volatile uint32_t mask;              /* the knobs locked, a bit each (SEQ_LK_*; 0.53: 32 of them) */
    volatile uint8_t val[SEQ_LK_PARAMS];
} lock_seq[SYNTH_TRACKS], lock_heard[SYNTH_TRACKS],
  lock_pat[SYNTH_TRACKS];                /* (0.62) the pattern's on every step of the track (SEQ_STEP_ALL): under
                                          * its steps' own, while it plays */
/* (0.63) the tracks whose locks and sound heard are a pattern's that plays no more (another came in): gone once the
 * track has rung out, unless a step of the new one has brought its own (app_render, seq_apply) */
static uint8_t lock_stale;
/* (0.62) a step's locks gliding (SEQ_LK_SLIDE): each knob from where it was to its lock, over the slide's samples */
static struct {
    volatile uint32_t mask;
    float from[SEQ_LK_PARAMS];
    uint32_t pos[SEQ_LK_PARAMS], len[SEQ_LK_PARAMS];
} slide[SYNTH_TRACKS];
#define LK_STEP_ONLY (1u << SEQ_LK_COND | 1u << SEQ_LK_SLIDE)   /* a step's own: no knob's */
/* the knobs that glide (not a choice: a sound, a filter's TYPE, a CURVE, a RANGE) */
#define LK_GLIDES (((1u << SEQ_LK_PARAMS) - 1u) & ~(LK_STEP_ONLY | 1u << SEQ_LK_SOUND | 1u << SEQ_LK_FLT_TYPE | \
                                                  1u << SEQ_LK_CURVE | 1u << SEQ_LK_RANGE))

/* the steps' sounds (SEQ_LK_SOUND, a preset's): those the pattern playing names, ready in RAM (the main loop's
 * step_sounds_update, from the presets), so that the audio interrupt takes one at its step as it takes a knob's lock;
 * a sound not among them (more than STEP_SOUNDS) plays the track's own. (0.57) Room for the pattern playing's and
 * the queued one's, STEP_SOUNDS each (STEP_SOUND_SLOTS): the next one's in from its first step, even when every sound
 * in both differs. Each track's: the step's playing (snd_seq),
 * the step held (snd_heard: over it; SND_OWN its own sound, a step without one held), its index + 1, 0
 * none. The track's own sound (set) is never touched: its knobs, SAVE and the presets are its own */
#define STEP_SOUNDS 16u                  /* a pattern's, at most (0.62; 8 before) */
#define STEP_SOUND_SLOTS (2u * STEP_SOUNDS)
#define SND_OWN 0xFFu
typedef struct {
    uint8_t used, engine, drum, mod_set;
    int8_t id;
    uint8_t osc[3], tune, shape[3], lfo[3], env[PRESET_ENV_N];   /* (0.58: SUSTAIN, CURVE; one saved before: 70, LIN) */
    uint8_t flt[PRESET_FLT_N];               /* its filter (one saved before: open) */
    uint8_t vel;                             /* (0.62) its filter's VEL */
    uint8_t chr[PRESET_CHR_N];               /* (0.71) its CHARACTER and SUB (one saved before: none) */
    grav_controls_t controls;
} step_sound_t;
static step_sound_t step_sound[STEP_SOUND_SLOTS];
static volatile uint8_t snd_seq[SYNTH_TRACKS], snd_heard[SYNTH_TRACKS];
static volatile uint8_t snd_pat[SYNTH_TRACKS];   /* (0.62) the pattern's sound of the track (SEQ_STEP_ALL's) */

static uint32_t step_sound_find(uint32_t engine, int id, int drum)   /* index + 1, 0 none */
{
    for (uint32_t i = 0; i < STEP_SOUND_SLOTS; i++)
        if (step_sound[i].used && step_sound[i].engine == engine && step_sound[i].id == id &&
            step_sound[i].drum == (uint8_t)!!drum)
            return i + 1u;
    return 0;
}

static inline __attribute__((always_inline)) const step_sound_t *snd_of(uint32_t t)   /* the sound a track plays now: a step's (0.62: the pattern's), or 0
                                                 * its own */
{
    const uint32_t h = snd_heard[t], q = snd_seq[t] ? snd_seq[t] : snd_pat[t];
    if (h)
        return h == SND_OWN ? 0 : &step_sound[h - 1u];
    return q ? &step_sound[q - 1u] : 0;
}

/* (0.62) a knob as the track's steps have it now (a step's lock, gliding to it), the pattern's, or own */
static inline __attribute__((always_inline)) float lock_now_own_in(uint32_t t, uint32_t p, float own)
{
    if (lock_seq[t].mask >> p & 1u) {
        const float v = (float)lock_seq[t].val[p];
        if ((slide[t].mask >> p & 1u) && slide[t].pos[p] < slide[t].len[p])
            return slide[t].from[p] + (v - slide[t].from[p]) * ((float)slide[t].pos[p] / (float)slide[t].len[p]);
        return v;
    }
    if (lock_pat[t].mask >> p & 1u)
        return (float)lock_pat[t].val[p];
    return own;
}
static float lock_now_own(uint32_t t, uint32_t p, float own) { return lock_now_own_in(t, p, own); }

/* a knob as the track plays it: the step held's lock, or as its steps have it */
static inline __attribute__((always_inline)) float lockedf_in(uint32_t t, uint32_t p, int32_t own)
{
    if (lock_heard[t].mask >> p & 1u)
        return (float)lock_heard[t].val[p];
    return lock_now_own_in(t, p, (float)own);
}
static float lockedf(uint32_t t, uint32_t p, int32_t own) { return lockedf_in(t, p, own); }

static inline __attribute__((always_inline)) int32_t locked_in(uint32_t t, uint32_t p, int32_t own)
{
    if (lock_heard[t].mask >> p & 1u)
        return lock_heard[t].val[p];
    if (lock_seq[t].mask >> p & 1u) {
        if ((slide[t].mask >> p & 1u) && slide[t].pos[p] < slide[t].len[p])
            return (int32_t)(lockedf_in(t, p, own) + 0.5f);
        return lock_seq[t].val[p];
    }
    if (lock_pat[t].mask >> p & 1u)
        return lock_pat[t].val[p];
    return own;
}
static int32_t locked(uint32_t t, uint32_t p, int32_t own) { return locked_in(t, p, own); }
/* (1.8) the same two for the render, in RAM: it asks some thirty times a track, at every span */
static PLAT_RAM_CODE __attribute__((noinline)) float ram_lockedf(uint32_t t, uint32_t p, int32_t own) { return lockedf_in(t, p, own); }
static PLAT_RAM_CODE __attribute__((noinline)) int32_t ram_locked(uint32_t t, uint32_t p, int32_t own) { return locked_in(t, p, own); }

static uint32_t lock_flt_field(uint32_t p)  /* a filter's lock (RESONANCE .. KEY TRACK): its field in a sound */
{
    return p == SEQ_LK_RESONANCE ? PRESET_FLT_RES : p == SEQ_LK_FLT_TYPE ? PRESET_FLT_TYPE :
           p == SEQ_LK_ENV_AMT ? PRESET_FLT_ENV : PRESET_FLT_KEY;
}

static int32_t lock_top(uint32_t p)          /* a lock's top: 100, the filter's TYPE 5 (0.72; 2 before), CURVE and
                                             * RANGE 1 */
{
    return p == SEQ_LK_FLT_TYPE ? (int32_t)FLT_KNOB_TYPES - 1 : p == SEQ_LK_CURVE ? (int32_t)PRESET_CURVES - 1 :
           p == SEQ_LK_RANGE ? (int32_t)PRESET_RANGES - 1 : 100;
}

static uint32_t lock_env_field(uint32_t p)  /* an envelope's lock: its field (PRESET_ENV_*), PRESET_ENV_N none */
{
    return p >= SEQ_LK_ATTACK && p <= SEQ_LK_RELEASE ? p - SEQ_LK_ATTACK : p == SEQ_LK_SUSTAIN ? PRESET_ENV_SUSTAIN :
           p == SEQ_LK_CURVE ? PRESET_ENV_CURVE : p == SEQ_LK_RANGE ? PRESET_ENV_RANGE : PRESET_ENV_N;
}

static int32_t own_of(uint32_t t, uint32_t p, uint32_t h)   /* a lockable knob's own value: sound h's (a step's,
                                                             * index + 1), or (0, SND_OWN) the track's */
{
    const uint32_t d = (t - SYNTH_S_TRACKS) % SYNTH_D_TRACKS;
    const uint32_t s = t % SYNTH_S_TRACKS;
    if (h && h != SND_OWN) {
        const step_sound_t *o = &step_sound[h - 1u];
        const int mod = o->mod_set == PRESET_MOD;
        if (p <= SEQ_LK_OSC2) return o->osc[p];
        if (p == SEQ_LK_TUNE) return o->tune;
        if (p <= SEQ_LK_SHAPE2) return o->shape[p - SEQ_LK_SHAPE0];
        if (lock_env_field(p) < PRESET_ENV_N) return mod ? o->env[lock_env_field(p)] : trk_env[s][lock_env_field(p)];
        if (p == SEQ_LK_LFO_RATE || p == SEQ_LK_LFO_DEPTH) return mod ? o->lfo[p - SEQ_LK_LFO_RATE] : trk_mod[s][p - SEQ_LK_LFO_RATE];
        if (p == SEQ_LK_CUTOFF) return o->flt[PRESET_FLT_CUTOFF];
        if (p == SEQ_LK_FLT_TYPE) return flt_knob(o->flt[PRESET_FLT_TYPE], o->chr[PRESET_CHR_MODEL]);   /* (0.72) */
        if (p >= SEQ_LK_RESONANCE && p <= SEQ_LK_KEY_TRACK) return o->flt[lock_flt_field(p)];
        if (p == SEQ_LK_CLICK || p == SEQ_LK_COLOR) return p == SEQ_LK_CLICK ? o->controls.aux : o->controls.tune;
        if (p == SEQ_LK_VEL) return o->vel;
    }
    if (p == SEQ_LK_VEL)                     /* (0.62) a synth track's VEL */
        return trk_vel[s];
    if (p == SEQ_LK_CLICK || p == SEQ_LK_COLOR)   /* (0.60) a drum's CLICK page: kept in its controls' AUX, TUNE */
        return p == SEQ_LK_CLICK ? set.controls[t].aux : set.controls[t].tune;
    if (p == SEQ_LK_CUTOFF)
        return trk_flt[s][PRESET_FLT_CUTOFF];
    if (p == SEQ_LK_FLT_TYPE)                /* (0.72) with its model */
        return flt_knob(trk_flt[s][PRESET_FLT_TYPE], trk_chr[s][PRESET_CHR_MODEL]);
    if (p >= SEQ_LK_RESONANCE && p <= SEQ_LK_KEY_TRACK)   /* the rest of its filter */
        return trk_flt[s][lock_flt_field(p)];
    if (lock_env_field(p) < PRESET_ENV_N)    /* (0.37) a synth track's ENV; 0.58 ENV 2's */
        return trk_env[s][lock_env_field(p)];
    if (p == SEQ_LK_PAN) return set.pan[t];  /* the mixer's PAN, FILTER, RESONANCE */
    if (p == SEQ_LK_MIX_FLT) return set.mix_flt[t];
    if (p == SEQ_LK_MIX_RES) return set.mix_res[t];
    return p <= SEQ_LK_OSC2 ? osc_params[t][p] : p == SEQ_LK_TUNE ? drum_tune[d] :
           p <= SEQ_LK_SHAPE2 ? drum_shape[d][p - SEQ_LK_SHAPE0] : p == SEQ_LK_VOL ? set.vol[t] :
           p == SEQ_LK_SEND ? set.send[t] : trk_mod[s][p - SEQ_LK_LFO_RATE];   /* (0.37: a synth track's LFO) */
}

static int32_t lock_own(uint32_t t, uint32_t p)   /* a lockable knob's own value, the track's (0.51: the held step's
                                                   * sound's, if it has one; 0.62 the pattern's lock over it) */
{
    const int a = seq_lock_get(&seq.pat, t, SEQ_STEP_ALL, p);
    return a >= 0 ? a : own_of(t, p, snd_heard[t]);
}

/* (0.62) where a knob is as the track plays now, before a step's locks come (a slide's start) */
static float lock_now(uint32_t t, uint32_t p)
{
    const uint32_t q = snd_seq[t] ? snd_seq[t] : snd_pat[t];
    return lock_now_own(t, p, (float)own_of(t, p, q));
}

static int lock_param(uint32_t page, uint32_t index)   /* a page's knob: its lock (SEQ_LK_*), -1 if it has none */
{
    if (index >= 3u) return -1;
    if (page == PAGE_OSC)                    /* (a drum's DRUM page: TUNE, then its knobs 1 and 0) */
        return SYNTH_IS_DRUM(track_sel) ? (index == 0u ? SEQ_LK_TUNE : index == 1u ? SEQ_LK_OSC1 : SEQ_LK_OSC0)
                                        : (int)(SEQ_LK_OSC0 + index);
    if (page == PAGE_SHAPE && SYNTH_IS_DRUM(track_sel))
        return (int)(SEQ_LK_SHAPE0 + index);
    if (page == PAGE_CLICK && SYNTH_IS_DRUM(track_sel) && index < 2u)   /* (0.60) CLICK, COLOR */
        return index ? SEQ_LK_COLOR : SEQ_LK_CLICK;
    if (page == PAGE_CLICK && SYNTH_IS_DRUM(track_sel) && index == 2u && drum_k3(engine_shown()))
        return SEQ_LK_OSC2;                  /* (0.61) a snare's BODY, HI HAT's CLEAN: its third OSC byte, a drum's
                                              * lock unused before */
    if (page == PAGE_MIXER && index < 2u)
        return index ? SEQ_LK_SEND : SEQ_LK_VOL;
    if (page == PAGE_ENV && !SYNTH_IS_DRUM(track_sel))   /* a synth track's ATTACK, DECAY, RELEASE */
        return (int)(SEQ_LK_ATTACK + index);
    if (page == PAGE_ENV_2 && !SYNTH_IS_DRUM(track_sel))   /* (0.58) SUSTAIN, CURVE; 0.59 RANGE */
        return index == 0u ? SEQ_LK_SUSTAIN : index == 1u ? SEQ_LK_CURVE : SEQ_LK_RANGE;
    if (page == PAGE_MOD && !SYNTH_IS_DRUM(track_sel) && index < 2u)   /* and LFO RATE, LFO DEPTH */
        return (int)(SEQ_LK_LFO_RATE + index);
    if (page == PAGE_FILTER && !SYNTH_IS_DRUM(track_sel))   /* and CUTOFF; 0.53 RESONANCE, TYPE */
        return index == 0u ? SEQ_LK_CUTOFF : index == 1u ? SEQ_LK_RESONANCE : SEQ_LK_FLT_TYPE;
    if (page == PAGE_FLT_MOD && !SYNTH_IS_DRUM(track_sel))   /* ENV AMT, KEY TRACK; 0.62 VEL */
        return index == 2u ? SEQ_LK_VEL : index ? SEQ_LK_KEY_TRACK : SEQ_LK_ENV_AMT;
    if (page == PAGE_PAN && index == 0u)     /* any track's PAN, FILTER, RESONANCE */
        return SEQ_LK_PAN;
    if (page == PAGE_MIX_FLT && index < 2u)
        return index ? SEQ_LK_MIX_RES : SEQ_LK_MIX_FLT;
    return -1;
}

static int32_t clamp_percent(int32_t value)
{
    if (value < 0) return 0;
    if (value > 100) return 100;
    return value;
}
