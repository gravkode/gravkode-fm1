/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* A pattern's own sounds and mixer (1.3; HOME's PATTERN page: pattern_page.c): what is the song's kept while they play,
 * taken in at the pattern's first step, back once a pattern without comes in, saved with the pattern (seq/bank.h).
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* The tracks' sounds, voices and mixer are the song's: one set of them, every pattern's (set, osc_params, trk_* ...:
 * the live ones). A pattern may have its own SOUND (the eight sounds, VOICES) and MIXER (VOL, SEND, PAN, WIDTH, FILTER,
 * RESONANCE): while it plays the live ones are its, the song's kept here (pown.song), which is what the settings save.
 * EFFECT and TEMPO of its own are in the pattern itself (SEQ_PAT_FX, SEQ_PAT_TEMPO: the demos' since 0.57), the song's
 * kept likewise (pown.fx, seq.song_bpm). (1.7) MASTER, GLUE and EQ of its own are here (OWN_MASTER), taken in at once.
 * A track still ringing as the pattern changes keeps the sound and the fader it rang with until it is quiet, or until
 * its first step (or key) in the new one: pown.due */
#define OWN_SOUND 1u
#define OWN_MIX 2u
#define OWN_MASTER 4u                    /* (1.7) MASTER's three knobs, GLUE and EQ (BUS_COUNT) */
#define OWN_PARTS (OWN_SOUND | OWN_MIX | OWN_MASTER)
#define OWN_MASTER_N (3u + BUS_COUNT)
#define OWN_VERSION 1u

typedef struct {                         /* a track's sound (a preset's, without its name) */
    uint8_t engine, osc[3];
    uint8_t lfo[3], env[PRESET_ENV_N], flt[PRESET_FLT_N], vel, chr[PRESET_CHR_N];   /* a synth track's. A drum's: its
                                          * TUNE in lfo[0], its SHAPE in env[0..2], the rest 0 */
    grav_controls_t controls;
} own_snd_t;

typedef struct {                         /* as saved with the pattern: later versions may add to its end */
    uint8_t version, parts, more, rsv;   /* OWN_VERSION; OWN_SOUND, OWN_MIX: which of it is the pattern's; (1.7) in
                                          * more OWN_MASTER: a 1.3 .. 1.6 leaves it alone and plays the rest */
    uint8_t voices[SYNTH_S_TRACKS];
    uint8_t vol[SYNTH_TRACKS], send[SYNTH_TRACKS], pan[SYNTH_TRACKS], mix_flt[SYNTH_TRACKS], mix_res[SYNTH_TRACKS];
    uint8_t width[SYNTH_S_TRACKS];
    own_snd_t snd[SYNTH_TRACKS];
    int8_t preset[SYNTH_TRACKS];         /* the preset each sound came from, and (a bit each) whether changed since:
                                          * its name alone */
    uint8_t edited;
    uint8_t master[OWN_MASTER_N];        /* (1.7) with OWN_MASTER; a record of 1.3 .. 1.6 ends before it */
} own_rec_t;
#define OWN_SIZE_13 offsetof(own_rec_t, master)
_Static_assert(OWN_SIZE_13 == 1645u, "a pattern's own sounds and mixer as 1.3 saved them");
_Static_assert(sizeof(own_rec_t) <= BANK_OWN_MAX, "a pattern's own sounds and mixer fit its slot");

static struct {
    own_rec_t song;                      /* the song's, of the parts in on */
    union {                              /* the next pattern's own on their way in, or the one playing's on their way
                                          * into the flash (pown_save), or the settings (settings_rec) */
        own_rec_t r;
        settings_t s;
    } buf;
    const own_rec_t *src;                /* where the tracks due take the parts in on from (the others: the song's) */
    const own_rec_t *next;               /* the next pattern's (buf), once seq.next_ready; 0: none of its own */
    uint32_t sum, next_sum;              /* the pattern's own as saved or last seen changed (pown_sum) */
    volatile uint8_t on;                 /* the parts that are the pattern's now */
    volatile uint8_t due, apply;         /* the tracks that still have to change, and the parts that do */
    volatile uint8_t fresh;              /* the tracks whose sound changed: their name and page to see to (pown_names) */
    volatile uint8_t count;              /* changes so far */
    int8_t id[SYNTH_TRACKS];             /* a fresh track's preset and whether changed */
    uint8_t edited;
    uint8_t fx_on, fx[FX_N + 1u];        /* 1: the effect is the pattern's; the song's (its knobs, QUALITY) */
} pown PLAT_POOL;                        /* (1.8: in the pool, not .bss: with more code in RAM the Wi-Fi receive buffer,
                                         * behind it, went past what the radio's DMA reaches) */
static own_rec_t undo_own CACHE_RAM;     /* what goes with undo_pat: its own sounds and mixer (parts: which) */

static uint32_t own_parts(const own_rec_t *r) { return (r->parts | r->more) & OWN_PARTS; }

static void pown_master_get(uint8_t *v)      /* (1.7) MASTER's DRIVE, WARMTH, MIX, then GLUE's and EQ's knobs, as they are */
{
    for (uint32_t i = 0; i < OWN_MASTER_N; i++)
        v[i] = i < 3u ? (uint8_t)master_color[i] : bus_knob[i - 3u];
}

static void pown_master_put(const uint8_t *v)
{
    for (uint32_t i = 0; i < OWN_MASTER_N; i++)
        if (i < 3u)
            master_color[i] = v[i];
        else
            bus_knob[i - 3u] = v[i];
}

static void pown_snd_get(uint32_t t, own_snd_t *k)   /* a track's sound as it is */
{
    memset(k, 0, sizeof *k);
    k->engine = *track_engine(t);
    for (uint32_t i = 0; i < 3u; i++)
        k->osc[i] = (uint8_t)osc_params[t][i];
    k->controls = set.controls[t];
    if (SYNTH_IS_DRUM(t)) {
        const uint32_t d = t - SYNTH_S_TRACKS;
        k->lfo[0] = (uint8_t)drum_tune[d];
        for (uint32_t i = 0; i < 3u; i++)
            k->env[i] = (uint8_t)drum_shape[d][i];
        return;
    }
    for (uint32_t i = 0; i < 3u; i++)
        k->lfo[i] = (uint8_t)trk_mod[t][i];
    for (uint32_t i = 0; i < PRESET_ENV_N; i++)
        k->env[i] = (uint8_t)trk_env[t][i];
    for (uint32_t i = 0; i < PRESET_FLT_N; i++)
        k->flt[i] = (uint8_t)trk_flt[t][i];
    k->vel = (uint8_t)trk_vel[t];
    for (uint32_t i = 0; i < PRESET_CHR_N; i++)
        k->chr[i] = (uint8_t)trk_chr[t][i];
}

/* and put (in the audio interrupt, or under the lock); 0: it was that already, and nothing is touched */
static int pown_snd_put(uint32_t t, const own_snd_t *k)
{
    own_snd_t was;
    pown_snd_get(t, &was);
    if (!memcmp(&was, k, sizeof was))
        return 0;
    *track_engine(t) = k->engine;
    set.controls[t] = k->controls;
    sound_revision[t]++;                     /* (a note sounding: joined to the new sound, not cut) */
    for (uint32_t i = 0; i < 3u; i++)
        osc_params[t][i] = k->osc[i];
    if (SYNTH_IS_DRUM(t)) {
        const uint32_t d = t - SYNTH_S_TRACKS;
        drum_tune[d] = k->lfo[0];
        for (uint32_t i = 0; i < 3u; i++)
            drum_shape[d][i] = k->env[i];
        return 1;
    }
    for (uint32_t i = 0; i < 3u; i++)
        trk_mod[t][i] = k->lfo[i];
    for (uint32_t i = 0; i < PRESET_ENV_N; i++)
        trk_env[t][i] = k->env[i];
    for (uint32_t i = 0; i < PRESET_FLT_N; i++)
        trk_flt[t][i] = k->flt[i];
    trk_vel[t] = k->vel;
    for (uint32_t i = 0; i < PRESET_CHR_N; i++)
        trk_chr[t][i] = k->chr[i];
    return 1;
}

static void pown_mix_get(own_rec_t *r, uint32_t t)
{
    r->vol[t] = set.vol[t], r->send[t] = set.send[t], r->pan[t] = set.pan[t];
    r->mix_flt[t] = set.mix_flt[t], r->mix_res[t] = set.mix_res[t];
    if (!SYNTH_IS_DRUM(t))
        r->width[t] = set.width[t];
}

static void pown_mix_put(settings_t *s, const own_rec_t *r, uint32_t t)   /* (into set, or the settings being saved) */
{
    s->vol[t] = r->vol[t], s->send[t] = r->send[t], s->pan[t] = r->pan[t];
    s->mix_flt[t] = r->mix_flt[t], s->mix_res[t] = r->mix_res[t];
    if (!SYNTH_IS_DRUM(t))
        s->width[t] = r->width[t];
}

static void pown_take(own_rec_t *r, uint32_t parts)   /* the live ones of these parts, into r */
{
    if (parts & OWN_SOUND) {
        memcpy(r->voices, set.trk_voices, sizeof r->voices);
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
            pown_snd_get(t, &r->snd[t]);
            r->preset[t] = preset_id[t];
        }
        r->edited = ui.preset_edited;
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS && (parts & OWN_MIX); t++)
        pown_mix_get(r, t);
    if (parts & OWN_MASTER)
        pown_master_get(r->master);
}

/* a sum of the parts: r's, or (r 0) the live ones, equal when they are */
static uint32_t pown_sum(const own_rec_t *r, uint32_t parts)
{
    uint32_t h = 2166136261u;
#define SUM(p, n) for (uint32_t i_ = 0; i_ < (n); i_++) h = (h ^ ((const uint8_t *)(p))[i_]) * 16777619u
    if (parts & OWN_SOUND) {
        SUM(r ? r->voices : set.trk_voices, sizeof r->voices);
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
            own_snd_t k;
            if (!r)
                pown_snd_get(t, &k);
            SUM(r ? &r->snd[t] : &k, sizeof k);
        }
    }
    if (parts & OWN_MIX) {
        SUM(r ? r->vol : set.vol, sizeof r->vol);
        SUM(r ? r->send : set.send, sizeof r->send);
        SUM(r ? r->pan : set.pan, sizeof r->pan);
        SUM(r ? r->mix_flt : set.mix_flt, sizeof r->mix_flt);
        SUM(r ? r->mix_res : set.mix_res, sizeof r->mix_res);
        SUM(r ? r->width : set.width, sizeof r->width);
    }
    if (parts & OWN_MASTER) {
        uint8_t v[OWN_MASTER_N];
        pown_master_get(v);
        SUM(r ? r->master : v, sizeof v);
    }
#undef SUM
    return h;
}

/* ------------------------------------------------- the change (the audio interrupt, or under the lock) --- */
static void pown_due(uint32_t t)              /* track t, if it still has to: its new sound and mixer now */
{
    if (!(pown.due >> t & 1u))
        return;
    pown.due &= (uint8_t)~(1u << t);
    const own_rec_t *const snd = pown.on & OWN_SOUND ? pown.src : &pown.song, *const mix = pown.on & OWN_MIX ? pown.src : &pown.song;
    if ((pown.apply & OWN_SOUND) && pown_snd_put(t, &snd->snd[t])) {
        pown.id[t] = snd->preset[t];
        pown.edited = (uint8_t)((pown.edited & ~(1u << t)) | (snd->edited & 1u << t));
        pown.fresh |= (uint8_t)(1u << t);
    }
    if (pown.apply & OWN_MIX)
        pown_mix_put(&set, mix, t);
    pown.count++;
}

static void pown_settle(void)                 /* every track still due (before anything reads or changes the live ones) */
{
    for (uint32_t t = 0; t < SYNTH_TRACKS && pown.due; t++)
        pown_due(t);
}

/* the parts apply change: to the pattern's (src) where on has them, else back to the song's; tails: a track ringing
 * as it rang (not one its arp plays on: its arp is the new sound's) */
static void pown_go(uint32_t apply, int tails)
{
    pown.apply = (uint8_t)apply;
    if (!apply)
        return;
    if (apply & OWN_SOUND) {
        memcpy(set.trk_voices, pown.on & OWN_SOUND ? pown.src->voices : pown.song.voices, sizeof set.trk_voices);
        synth_set_tracks(&synth, set.trk_voices);
    }
    if (apply & OWN_MASTER)
        pown_master_put(pown.on & OWN_MASTER ? pown.src->master : pown.song.master);
    pown.due = apply & (OWN_SOUND | OWN_MIX) ? 0xFFu : 0u;
    for (uint32_t t = 0; t < SYNTH_TRACKS && pown.due; t++)
        if (!tails || !track_ringing(t) || arp_mode(t) || (!SYNTH_IS_DRUM(t) && seq.arp[t].mode))
            pown_due(t);
    pown.count++;
}

static void pown_in(const own_rec_t *r, int tails)   /* a pattern came in, r its own (0: none): r stays until none is due */
{
    const uint32_t want = r ? own_parts(r) : 0u, was = pown.on;
    pown_settle();
    pown_take(&pown.song, want & ~was);        /* (the song's, as they are now, kept) */
    pown.on = (uint8_t)want;
    pown.src = r;
    seq.next_ready = 0;                      /* (a pattern readied before it: its arps as things were) */
    pown_go(want | was, tails);
}

static void pown_part(uint32_t part, int to)  /* PATTERN's SOUND, MIXER: the pattern's own from now, or the song's again */
{
    pown_settle();
    seq.next_ready = 0;
    if (to) {
        pown_take(&pown.song, part);           /* (nothing heard: its own begin as the song's) */
        pown.on |= (uint8_t)part;
    } else {
        pown.on &= (uint8_t)~part;
        pown_go(part, 0);
    }
    pown.sum = pown_sum(0, pown.on);
}

static void pown_swap(own_rec_t *u)           /* UNDO: what goes with the pattern and what goes with the one kept */
{
    const uint32_t a = pown.on, b = own_parts(u);
    pown_settle();
    seq.next_ready = 0;
    if ((a | b) & OWN_SOUND) {
        uint8_t v[SYNTH_S_TRACKS];
        memcpy(v, set.trk_voices, sizeof v);
        if (!(a & OWN_SOUND))
            memcpy(pown.song.voices, v, sizeof v);
        memcpy(set.trk_voices, b & OWN_SOUND ? u->voices : pown.song.voices, sizeof v);
        if (a & OWN_SOUND)
            memcpy(u->voices, v, sizeof v);
        synth_set_tracks(&synth, set.trk_voices);
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        if ((a | b) & OWN_SOUND) {
            own_snd_t k;
            const int8_t id = preset_id[t];
            const uint8_t bit = (uint8_t)(1u << t), ed = ui.preset_edited & bit;
            pown_snd_get(t, &k);
            if (!(a & OWN_SOUND)) {
                pown.song.snd[t] = k;
                pown.song.preset[t] = id;
                pown.song.edited = (uint8_t)((pown.song.edited & ~bit) | ed);
            }
            const own_rec_t *const to = b & OWN_SOUND ? u : &pown.song;
            if (pown_snd_put(t, &to->snd[t])) {
                pown.id[t] = to->preset[t];
                pown.edited = (uint8_t)((pown.edited & ~bit) | (to->edited & bit));
                pown.fresh |= bit;
            }
            if (a & OWN_SOUND) {
                u->snd[t] = k;
                u->preset[t] = id;
                u->edited = (uint8_t)((u->edited & ~bit) | ed);
            }
        }
        if ((a | b) & OWN_MIX) {
            const settings_t *const s = &set;
            const uint8_t m[6] = {s->vol[t], s->send[t], s->pan[t], s->mix_flt[t], s->mix_res[t],
                                  SYNTH_IS_DRUM(t) ? 0u : s->width[t]};
            if (!(a & OWN_MIX))
                pown_mix_get(&pown.song, t);
            pown_mix_put(&set, b & OWN_MIX ? u : &pown.song, t);
            if (a & OWN_MIX) {
                u->vol[t] = m[0], u->send[t] = m[1], u->pan[t] = m[2], u->mix_flt[t] = m[3], u->mix_res[t] = m[4];
                if (!SYNTH_IS_DRUM(t))
                    u->width[t] = m[5];
            }
        }
    }
    if ((a | b) & OWN_MASTER) {
        uint8_t v[OWN_MASTER_N];
        pown_master_get(v);
        if (!(a & OWN_MASTER))
            memcpy(pown.song.master, v, sizeof v);
        pown_master_put(b & OWN_MASTER ? u->master : pown.song.master);
        if (a & OWN_MASTER)
            memcpy(u->master, v, sizeof v);
    }
    u->parts = (uint8_t)a;
    u->more = 0;
    pown.on = (uint8_t)b;
    pown.sum = pown_sum(0, b);
    pown.count++;
}

static void swap8(uint8_t *a, uint8_t *b)
{
    const uint8_t x = *a;
    *a = *b;
    *b = x;
}

/* (1.13) UNDO of CLEAR's sound: the song's sounds and mixer kept in u (undo_song: the parts, the tracks) and those now,
 * swapped: the live ones or, while a pattern with its own plays, the song's waiting. Under the lock */
static void pown_swap_song(own_rec_t *u)
{
    const int live = !(pown.on & OWN_SOUND), mix = !(pown.on & OWN_MIX);
    uint8_t *const voices = live ? set.trk_voices : pown.song.voices;
    pown_settle();
    seq.next_ready = 0;
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        const uint8_t bit = (uint8_t)(1u << t);
        if (!(undo_song.tracks & bit))
            continue;
        if (undo_song.parts & OWN_SOUND) {
            own_snd_t k = pown.song.snd[t];
            int8_t id = pown.song.preset[t];
            uint8_t ed = pown.song.edited & bit;
            if (live) {
                pown_snd_get(t, &k);
                id = preset_id[t];
                ed = ui.preset_edited & bit;
                pown_snd_put(t, &u->snd[t]);
                pown.id[t] = u->preset[t];
                pown.edited = (uint8_t)((pown.edited & ~bit) | (u->edited & bit));
                pown.fresh |= bit;
            } else {
                pown.song.snd[t] = u->snd[t];
                pown.song.preset[t] = u->preset[t];
                pown.song.edited = (uint8_t)((pown.song.edited & ~bit) | (u->edited & bit));
            }
            u->snd[t] = k;
            u->preset[t] = id;
            u->edited = (uint8_t)((u->edited & ~bit) | ed);
            if (t < SYNTH_S_TRACKS)
                swap8(&voices[t], &u->voices[t]);
        }
        if (undo_song.parts & OWN_MIX) {
#define MIX(f) swap8(mix ? &set.f[t] : &pown.song.f[t], &u->f[t])
            MIX(vol), MIX(send), MIX(pan), MIX(mix_flt), MIX(mix_res);
            if (t < SYNTH_S_TRACKS)
                MIX(width);
#undef MIX
        }
        if (t < SYNTH_S_TRACKS) {
            const uint8_t m = (uint8_t)(15u << 4u * (t & 1u));
            uint8_t *const c = chord_byte(&set, t), *const k = &undo_song.chord[t >> 1], x = (uint8_t)((*c ^ *k) & m);
            *c ^= x;
            *k ^= x;
        }
    }
    uint32_t n = 0;                          /* (another track may have taken its voices since) */
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        n += voices[t];
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        for (; n > SYNTH_POLY_VOICES && (undo_song.tracks >> t & 1u) && voices[t]; n--)
            voices[t]--;
    synth_set_tracks(&synth, set.trk_voices);
    if (undo_song.tracks == 0xFFu)
        swap8(&set.mute, &undo_song.mute), swap8(&ui.solo, &undo_song.solo);
    pown.count++;
}

/* the audio interrupt: the pattern queued is in from here (app_render, at seq.change_at) */
static void pown_change(void)
{
    const own_rec_t *const r = pown.next;
    pown.next = 0;
    pown_in(r, 1);
    pown.sum = pown.next_sum;
}

static uint32_t pown_waiting(void) { return pown.due; }

/* ------------------------------------------------------------------------------------ the main loop's --- */
static int pown_ok(const own_rec_t *r, uint32_t size)   /* one from the flash (a computer's perhaps): every value in range */
{
    if (size < OWN_SIZE_13 || !r->version || !own_parts(r))
        return 0;
    if (own_parts(r) & OWN_MASTER) {
        if (size < sizeof *r || r->master[0] > 100u || r->master[1] > 100u || r->master[2] > 100u || !bus_valid(r->master + 3))
            return 0;
    }
    if (r->parts & OWN_SOUND) {
        uint32_t voices = 0;
        for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {
            if (r->voices[t] > 4u)
                return 0;
            voices += r->voices[t];
        }
        if (voices > SYNTH_POLY_VOICES)
            return 0;
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
            const own_snd_t *const k = &r->snd[t];
            const int drum = SYNTH_IS_DRUM(t);
            if (drum ? !grav_engine_is_drum(k->engine) : k->engine >= GRAV_ENGINE_COUNT)
                return 0;
            uint32_t top = 0;
            for (uint32_t i = 0; i < 3u; i++) {
                top = k->osc[i] > top ? k->osc[i] : top;
                top = i < 2u && k->lfo[i] > top ? k->lfo[i] : top;
            }
            for (uint32_t i = 0; i <= PRESET_ENV_SUSTAIN; i++)
                top = k->env[i] > top ? k->env[i] : top;
            for (uint32_t i = 0; i < PRESET_FLT_N; i++)
                top = k->flt[i] > top ? k->flt[i] : top;
            if (top > 100u || k->lfo[2] > 101u || k->env[PRESET_ENV_CURVE] >= PRESET_CURVES ||
                k->env[PRESET_ENV_RANGE] >= PRESET_RANGES || k->flt[PRESET_FLT_TYPE] >= PRESET_FLT_TYPES ||
                k->vel > PRESET_VEL_MAX || !chr_ok(k->chr) || !grav_controls_valid(k->engine, &k->controls))
                return 0;
        }
    }
    if (r->parts & OWN_MIX)
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            if (r->vol[t] > 100u || r->send[t] > 100u || r->pan[t] > 100u || r->mix_flt[t] > 100u || r->mix_res[t] > 100u ||
                (!SYNTH_IS_DRUM(t) && r->width[t] > 100u))
                return 0;
    return 1;
}

static const own_rec_t *pown_saved(uint32_t n)   /* what pattern n (BANK_CLIP: the copy) has of its own, in the flash; 0 */
{
    uint32_t size;
    const own_rec_t *const r = (const own_rec_t *)bank_own(&bank, n, &size);
    return r && pown_ok(r, size) ? r : 0;
}

static void pown_buf_take(void)               /* buf about to hold something else */
{
    uint32_t f = plat_lock();
    if (pown.src == &pown.buf.r)
        pown_settle();
    if (pown.next) {
        seq.next_ready = 0;                  /* (the next pattern readied again: patterns) */
        pown.next = 0;
    }
    plat_unlock(f);
}

static const own_rec_t *pown_load(uint32_t n)   /* pattern n's own into buf, its sum in next_sum; 0: none */
{
    const own_rec_t *const r = pown_saved(n);
    if (!r)
        return 0;
    pown_buf_take();
    memcpy(&pown.buf.r, r, sizeof pown.buf.r);
    pown.next_sum = pown_sum(&pown.buf.r, own_parts(&pown.buf.r));
    return &pown.buf.r;
}

static void pown_save(void)                   /* a save of the pattern playing begun (bank_begin): its own with it */
{
    if (!pown.on)
        return;
    pown_buf_take();
    memset(&pown.buf.r, 0, sizeof pown.buf.r);
    uint32_t f = plat_lock();
    pown_settle();
    pown.buf.r.version = OWN_VERSION;
    pown.buf.r.parts = pown.on & (OWN_SOUND | OWN_MIX);
    pown.buf.r.more = pown.on & OWN_MASTER;
    pown_take(&pown.buf.r, pown.on);
    plat_unlock(f);
    bank_with(&bank, &pown.buf.r, sizeof pown.buf.r);
}

/* the next pattern can wait to be readied: a track still rings with the sound before this one, which takes its own from
 * buf then, and this pattern's end is over four 16ths away (its save and the readying take a few frames) */
static int pown_tails(void)
{
    return pown.due && pown.src == &pown.buf.r && seq_length(&seq.pat) > seq.pat_steps + 4u;
}

static int pown_saving(void) { return bank_busy(&bank) && bank.w_own; }   /* buf on its way into the flash */

static void pown_keep(void)                   /* each frame: the pattern's own turned: an edit of it, saved with it */
{
    if (!pown.on || pown.due)                  /* (some still to come in: a knob turned settles them first) */
        return;
    const uint8_t count = pown.count;
    const uint32_t sum = pown_sum(0, pown.on);
    uint32_t f = plat_lock();
    if (count == pown.count && !pown.due && sum != pown.sum) {   /* (not another pattern's, just in) */
        pown.sum = sum;
        seq.edits++;
    }
    plat_unlock(f);
}

static void pown_arps(const own_rec_t *r)     /* under the lock, with next_ready: the arps the next pattern's sounds have */
{
    const int its = r && (r->parts & OWN_SOUND);
    seq.next_arps = (uint8_t)(its || (pown.on & OWN_SOUND));
    for (uint32_t t = 0; t < SYNTH_S_TRACKS && seq.next_arps; t++) {
        const grav_controls_t *const c = &(its ? r : &pown.song)->snd[t].controls;
        seq.next_arp[t].mode = (uint8_t)arp_c_mode(c);
        seq.next_arp[t].rate = ARP_TICKS[arp_c_rate(c) % GRAV_ECHO_TIMES];
        seq.next_arp[t].octaves = (uint8_t)arp_c_octaves(c);
        seq.next_arp[t].gate = (uint8_t)arp_c_gate(c);
        seq.next_arp[t].hold = (uint8_t)arp_c_hold(c);
    }
}
