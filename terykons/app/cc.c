/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* (0.76) MIDI in's control changes, the main loop's: each one midi.c kept, on the tracks a note on its channel plays,
 * its knob set as if turned there (the track's own sound, marked *; nothing said: a computer sends many). Recording
 * live, on the track selected, a lock on the step playing instead, as a knob turned with REC held.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static void controls_auto(uint32_t t);

/* a control change's knob on track t (MIDI_CC_NUM's slot i): its lock (SEQ_LK_*), -1 none there. The OSC page's K1..K3
 * as their knobs go (a drum's DRUM page: TUNE, DECAY, TONE) */
static int cc_param(uint32_t i, uint32_t t)
{
    const int drum = SYNTH_IS_DRUM(t);
    switch (MIDI_CC_NUM[i % MIDI_CC_SLOTS]) {
    case 1: return drum ? -1 : SEQ_LK_LFO_DEPTH;     /* the modulation wheel */
    case 7: return SEQ_LK_VOL;
    case 10: return SEQ_LK_PAN;
    case 16: return drum ? SEQ_LK_TUNE : SEQ_LK_OSC0;
    case 17: return SEQ_LK_OSC1;
    case 18: return drum ? SEQ_LK_OSC0 : SEQ_LK_OSC2;
    case 71: return drum ? -1 : SEQ_LK_RESONANCE;
    case 72: return drum ? -1 : SEQ_LK_RELEASE;
    case 73: return drum ? -1 : SEQ_LK_ATTACK;
    case 74: return drum ? -1 : SEQ_LK_CUTOFF;
    case 75: return drum ? -1 : SEQ_LK_DECAY;
    case 76: return drum ? -1 : SEQ_LK_LFO_RATE;
    case 91: return SEQ_LK_SEND;
    default: return -1;
    }
}

/* track t's knob p (SEQ_LK_*) at v (0..100), its own: 1 if it changed */
static int cc_own_set(uint32_t t, uint32_t p, int32_t v)
{
    const uint32_t s = t % SYNTH_S_TRACKS, d = (t - SYNTH_S_TRACKS) % SYNTH_D_TRACKS;
    uint8_t *b = p == SEQ_LK_VOL ? &set.vol[t] : p == SEQ_LK_SEND ? &set.send[t] : p == SEQ_LK_PAN ? &set.pan[t] : 0;
    if (b) {
        if (*b == (uint8_t)v)
            return 0;
        *b = (uint8_t)v;
        return 1;
    }
    volatile int32_t *w = p <= SEQ_LK_OSC2 ? &osc_params[t][p] : p == SEQ_LK_TUNE ? &drum_tune[d] :
                          p == SEQ_LK_LFO_RATE || p == SEQ_LK_LFO_DEPTH ? &trk_mod[s][p - SEQ_LK_LFO_RATE] :
                          p == SEQ_LK_CUTOFF ? &trk_flt[s][PRESET_FLT_CUTOFF] :
                          p == SEQ_LK_RESONANCE ? &trk_flt[s][lock_flt_field(p)] :
                          lock_env_field(p) < PRESET_ENV_N ? &trk_env[s][lock_env_field(p)] : 0;
    if (!w || *w == v)
        return 0;
    *w = v;
    return 1;
}

static void midi_cc(void)
{
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        uint32_t f = plat_lock();
        const uint32_t m = midi_cc_new[t];
        midi_cc_new[t] = 0;
        plat_unlock(f);
        for (uint32_t i = 0; i < MIDI_CC_SLOTS; i++) {
            const int p = m >> i & 1u ? cc_param(i, t) : -1;
            if (p < 0)
                continue;
            const int32_t v = clamp(((int32_t)midi_cc_val[t][i] * 100 + 63) / 127, 0, lock_top((uint32_t)p));
            if (ui.rec && seq.playing && t == track_sel) {   /* recording live: a lock on the step playing */
                const int32_t step = seq.step[t];
                if (step < 0)
                    continue;
                f = plat_lock();
                rec_keep();
                const int full = seq_lock_set(&seq.pat, t, (uint32_t)step, (uint32_t)p, v) < 0;
                lock_seq[t].val[p] = (uint8_t)v;   /* (heard now, as the step plays) */
                lock_seq[t].mask |= 1u << p;
                seq.edits++;
                plat_unlock(f);
                lock_hear();
                if (full)
                    app_say("LOCKS", "FULL");
                continue;
            }
            pown_now();                       /* (1.3) */
            if (!cc_own_set(t, (uint32_t)p, v))
                continue;
            set_dirty = 1;
            if (t == track_sel)              /* (the screen redrawn only for a knob it shows: a computer's stream of
                                              * them leaves the rest, as 0.55's MIDI in does) */
                for (uint32_t k = 0; k < 3u; k++)
                    if (lock_param(active_page, k) == p)
                        ui.redraw = 1;
            if (p != SEQ_LK_VOL && p != SEQ_LK_SEND && p != SEQ_LK_PAN &&
                !(ui.preset_edited >> t & 1u)) {   /* (the sound's knobs: its preset's name marked *) */
                ui.preset_edited |= (uint8_t)(1u << t);
                if (t == track_sel)
                    ui.redraw = 1;
            }
            if (p == SEQ_LK_OSC2 && !SYNTH_IS_DRUM(t) && grav_controls_fm(*track_engine(t)))
                controls_auto(t);            /* (a 6-OP engine's patch: its controls with it) */
        }
    }
}
