/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* CLEAR (1.13): SEQ held and REC, the selected track; HOME held and REC, the pattern playing. Pressed: the steps and the
 * automation are gone at once. REC kept down CLEAR_MS: the sound too, as on a new FM-1 (the pattern's: the eight sounds and
 * the mixer). HOME + SEQ brings all of it back. Its screen: overlays.c, draw_clear.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

#define CLR_TRACK 1u
#define CLR_PATTERN 2u
#define CLEAR_TAP_MS 200u                    /* (a tap: the bar does not begin) */
#define CLEAR_MS 1000u
#define CLEAR_BARS 16u
#define CLEAR_SHOWN_MS 1500u                 /* its screen, after REC is let go */
static struct {
    uint32_t at, edits;                      /* REC pressed, when; the pattern's edits after what was cleared */
    uint8_t what, track, at_pattern;
    uint8_t down;                            /* REC still held */
    uint8_t bar;                             /* 0..CLEAR_BARS of the time until the sound */
    uint8_t sound;                           /* the sound is gone too */
    uint8_t undo_n;                          /* undo_count as the pattern before it was kept */
} clr;

/* a new FM-1's sound of track t (settings_defaults, track_defaults, drum_defaults) */
static void sound_new(uint32_t t, own_snd_t *k)
{
    memset(k, 0, sizeof *k);
    grav_controls_init(&k->controls);
    if (SYNTH_IS_DRUM(t)) {
        const uint32_t d = t - SYNTH_S_TRACKS;
        float shape[3];
        k->engine = DRUM_ENGINE[d];
        k->osc[0] = DRUM_OSC[d][0], k->osc[1] = DRUM_OSC[d][1], k->osc[2] = DRUM_K3[d];
        k->lfo[0] = 50;
        grav_drum_shape(k->engine, (float)DRUM_OSC[d][2] * 0.01f, shape);
        for (uint32_t i = 0; i < 3u; i++)
            k->env[i] = (uint8_t)(shape[i] * 100.0f + 0.5f);
        return;
    }
    k->engine = TRACK_ENGINE[t];
    k->osc[0] = 65, k->osc[1] = 50, k->osc[2] = 75;
    memcpy(k->lfo, MOD_DEFAULT, 3);
    memcpy(k->env, ENV_DEFAULT, PRESET_ENV_N);
    memcpy(k->flt, FLT_DEFAULT, PRESET_FLT_N);
}

/* the live sounds of these tracks (all: the pattern's eight, and the mixer) as on a new FM-1: 1 if any is not; put: made so,
 * under the lock. A track's own LENGTH, SWING and SPEED with it (the pattern's went with its steps), its chord and VOICES: one
 * (none while the others have them all) */
static int clear_new(uint32_t tracks, int all, int put)
{
    int d = all && (set.mute || ui.solo);
    uint32_t voices = 0;
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        voices += set.trk_voices[t];
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        if (!(tracks >> t & 1u))
            continue;
        own_snd_t k, was;
        sound_new(t, &k);
        pown_snd_get(t, &was);
        d |= memcmp(&was, &k, sizeof k) != 0;
        if (put) {
            pown_snd_put(t, &k);
            pown.edited &= (uint8_t)~(1u << t);
            pown.fresh |= (uint8_t)(1u << t);     /* (its preset's name, its page: pown_names) */
        }
        if (!all)
            d |= seq_track_reset(&seq.pat, t, put);
        if (SYNTH_IS_DRUM(t)) {
            if (put)
                memset(drum_memory[t - SYNTH_S_TRACKS], 0, sizeof drum_memory[0]);
        } else {
            const uint8_t v = all || set.trk_voices[t] || voices < SYNTH_POLY_VOICES, chord = (uint8_t)(15u << 4u * (t & 1u));
            d |= set.trk_voices[t] != v || (*chord_byte(&set, t) & chord);
            if (put) {
                set.trk_voices[t] = v;
                *chord_byte(&set, t) &= (uint8_t)~chord;
            }
        }
        if (all) {
            uint8_t *const at[6] = {&set.vol[t], &set.send[t], &set.pan[t], &set.mix_flt[t], &set.mix_res[t],
                                    SYNTH_IS_DRUM(t) ? 0 : &set.width[t]};
            static const uint8_t to[6] = {100, 100, 50, MIX_FLT_OFF, MIX_RES_DEFAULT, 0};
            for (uint32_t i = 0; i < 6u && at[i]; i++) {
                d |= *at[i] != to[i];
                if (put)
                    *at[i] = to[i];
            }
        }
    }
    if (put && all)
        set.mute = 0;
    return d;
}

static void clear_say(int empty)             /* CLEAR S2, S2 EMPTY; CLEAR PATTERN 1, PATTERN 1 EMPTY */
{
    char t[16];
    const char *n = TRACK_NAME[clr.track];
    if (clr.what == CLR_PATTERN) {
        pattern_text(clr.at_pattern, t);
        n = t;
    }
    app_say(empty ? n : "CLEAR", empty ? "EMPTY" : n);
}

static int clear_kept(void)                  /* what UNDO has is the pattern as it was before this clear */
{
    return clr.undo_n == undo_count && undo_of == (int8_t)seq.pattern && !undo_sound && !undo_done;
}

/* the selected track's steps off and its automation gone (its LENGTH kept) */
static void track_clear(void)
{
    uint32_t f = plat_lock();
    undo_keep();                             /* (0.49: HOME + SEQ undoes it) */
    for (uint32_t i = 0; i < SEQ_STEPS; i++)
        TRK.step[i].on = 0;
    seq_lock_clear(&seq.pat, track_sel, -1); /* (0.35: its locks too; 0.62 those on every step) */
    seq_lock_clear_all(&seq.pat, track_sel);
    seq.skip[track_sel] = 0;
    seq.edits++;
    lock_seq[track_sel].mask = lock_pat[track_sel].mask = 0;   /* (0.63) and those heard: with no step left to
                                                                * bring others, the last one's and the pattern's
                                                                * stayed on the track's keys until STOP */
    snd_seq[track_sel] = snd_pat[track_sel] = 0;
    slide[track_sel].mask = 0;
    plat_unlock(f);
    ui.step_held = -1;
}

/* REC pressed. Nothing left to clear: what UNDO has stays (a second tap does not take the first one's away) */
static void clear_press(uint32_t what)
{
    const int same = clr.what == what && clr.track == track_sel && clear_kept() && clr.edits == seq.edits;
    clr.what = (uint8_t)what;
    clr.track = track_sel;
    clr.at_pattern = seq.pattern;
    clr.at = plat_ms();
    clr.down = 1;
    clr.bar = clr.sound = 0;
    if (what == CLR_PATTERN ? !same : !seq_track_empty(&seq.pat, track_sel)) {
        if (what == CLR_PATTERN)
            pattern_put(0, 0);
        else
            track_clear();
        clr.undo_n = undo_count;
    } else if (!same)
        clr.undo_n = (uint8_t)(undo_count - 1u);   /* (none of this kept yet) */
    clr.edits = seq.edits;
    ui.clear_until = clr.at + CLEAR_SHOWN_MS;
    ui.redraw = 1;
    clear_say(0);
}

/* REC kept down: the sound (the eight and the mixer) as on a new FM-1. The pattern's own where it has or, before it was
 * cleared, had them: the song's stay as they are for the other patterns; else the song's */
static void clear_sound(void)
{
    const int all = clr.what == CLR_PATTERN;
    const uint32_t tracks = all ? 0xFFu : 1u << clr.track, parts = all ? OWN_SOUND | OWN_MIX : OWN_SOUND;
    clr.sound = 1;
    uint32_t f = plat_lock();
    pown_settle();
    if (clear_new(tracks, all, 0)) {
        const uint32_t speed = seq.pat.speed;
        if (!clear_kept() || undo_song.on)
            undo_keep();
        if (undo_of == (int8_t)seq.pattern) {
            const uint32_t its = undo_own.parts & parts;
            undo_song.on = 1;
            undo_song.parts = (uint8_t)(parts & ~its);
            undo_song.tracks = (uint8_t)tracks;
            undo_song.chord[0] = set.chord_12, undo_song.chord[1] = set.chord_34;
            undo_song.mute = set.mute, undo_song.solo = ui.solo;
            pown_take(&undo_own, undo_song.parts);
            if (its & ~pown.on)
                pown_part(its & ~pown.on, 1);
        }
        clear_new(tracks, all, 1);
        synth_set_tracks(&synth, set.trk_voices);
        seq_speeds(&seq, speed);
        pown.sum = pown_sum(0, pown.on);
        pown.count++;
        seq.edits++;
        set_dirty = 1;
    }
    plat_unlock(f);
    if (all) {
        ui.solo = 0;
        mutes_apply();
    }
    clr.undo_n = undo_count;
    clr.edits = seq.edits;
    clear_say(1);
}

static void clear_follow(void)               /* each frame: REC held on, let go; its screen over */
{
    const uint32_t now = plat_ms();
    if (clr.down) {
        const uint32_t held = now - clr.at;
        const int on = ui.btn >> B_REC & 1u && clr.at_pattern == seq.pattern;   /* (another pattern in: not its sound) */
        const uint32_t bar = !on || held < CLEAR_TAP_MS ? 0u : held >= CLEAR_MS ? CLEAR_BARS :
                             (held - CLEAR_TAP_MS) * CLEAR_BARS / (CLEAR_MS - CLEAR_TAP_MS);
        ui.clear_until = now + CLEAR_SHOWN_MS;
        clr.down = (uint8_t)on;
        ui.redraw |= bar != clr.bar;
        clr.bar = (uint8_t)bar;
        if (bar == CLEAR_BARS && !clr.sound)
            clear_sound();
    }
    if (ui.clear_until && now >= ui.clear_until) {
        ui.clear_until = 0;
        ui.redraw = 1;
    }
}
