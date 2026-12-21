/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The mixer: mutes and solos, the faders, PAN, FILTER and RESONANCE turned.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static uint8_t mixer_mutes(void) { return ui.solo ? (uint8_t)~ui.solo : set.mute; }

/* the mixer: a track muted (its steps start no notes, the ones sounding end), or on again */
static void mutes_apply(void)               /* the tracks the sequencer silences: all but the soloed, or the muted */
{
    const uint8_t m = mixer_mutes();
    uint32_t f = plat_lock();
    if (!song.on || !song.lifted) {
        seq.mute = m;
        if (!song.armed)
            seq.row_mute = m;                /* (the song just left: with the pattern's end) */
    } else if (seq.turns == song.turns)      /* (1.5) the song's row's, and the mixer's over them */
        seq.mute = m | song.now;
    plat_unlock(f);
}

static void mute_toggle(uint32_t t)
{
    set.mute ^= (uint8_t)(1u << t);
    mutes_apply();
    set_dirty = 1;
    ui.redraw = 1;
    app_say(TRACK_NAME[t], set.mute >> t & 1u ? "MUTE" : "ON");
}

/* a track soloed (the others silent while any is), or not; several at once; the mutes kept beneath */
static void solo_toggle(uint32_t t)
{
    ui.solo ^= (uint8_t)(1u << t);
    mutes_apply();
    ui.redraw = 1;
    app_say(TRACK_NAME[t], ui.solo >> t & 1u ? "SOLO" : "SOLO OFF");
}

/* the mixer's knobs: K1 the selected track's VOL (its fader, 0.27; before, its sound's LEVEL), K2 its SEND (its
 * share through the effect), K3 the effect's RETURN (HALL's AMOUNT since 0.32) */
static void mixer_turn(uint32_t index, int32_t e)
{
    char a[16], t[8];
    if (index == 0u) {                       /* its fader: the mixer's, not its sound's (a preset leaves it) */
        set.vol[track_sel] = (uint8_t)clamp((int32_t)set.vol[track_sel] + e, 0, 100);
        set_dirty = 1;
        int_text(set.vol[track_sel], t);
    } else if (index == 1u) {
        set.send[track_sel] = (uint8_t)clamp((int32_t)set.send[track_sel] + e, 0, 100);
        set_dirty = 1;
        int_text(set.send[track_sel], t);
        text_cat(t, "%");
    } else {
        fx_params[FX_HALL] = clamp_percent(fx_params[FX_HALL] + e);   /* (0.32: HALL's AMOUNT; DRY/WET before) */
        set_dirty = 1;
        int_text(fx_params[FX_HALL], t);
        text_cat(t, "%");
        app_say("RETURN", t);
        return;
    }
    a[0] = 0;
    text_cat(a, PARAM_NAME[PAGE_MIXER][index]);
    text_cat(a, " ");
    text_cat(a, TRACK_NAME[track_sel]);
    app_say(a, t);
}

/* a PAN as the screen says it: L50 .. L1, C, R1 .. R50 */
static void pan_text(uint32_t v, char *t)
{
    t[0] = 0;
    if (v == 50u) {
        text_cat(t, "C");
        return;
    }
    text_cat(t, v < 50u ? "L" : "R");
    int_text(v < 50u ? 50 - (int32_t)v : (int32_t)v - 50, t + 1);
}

/* SEL again, PAN: K1 the selected track's PAN (its dry sound's place; the effect's send stays mono) */
static void pan_turn(uint32_t index, int32_t e)
{
    char a[16], t[8];
    if (index == 1u && track_sel < SYNTH_S_TRACKS) {   /* (0.62) a synth track's WIDTH */
        set.width[track_sel] = (uint8_t)clamp((int32_t)set.width[track_sel] + e, 0, 100);
        set_dirty = 1;
        t[0] = 0;
        if (set.width[track_sel])
            int_text(set.width[track_sel], t);
        text_cat(t, set.width[track_sel] ? "%" : "OFF");
        a[0] = 0;
        text_cat(a, "WIDTH ");
        text_cat(a, TRACK_NAME[track_sel]);
        app_say(a, t);
        return;
    }
    if (index)
        return;
    set.pan[track_sel] = (uint8_t)clamp((int32_t)set.pan[track_sel] + e, 0, 100);
    set_dirty = 1;
    pan_text(set.pan[track_sel], t);
    a[0] = 0;
    text_cat(a, "PAN ");
    text_cat(a, TRACK_NAME[track_sel]);
    app_say(a, t);
}

/* the mixer's FILTER as text: OFF, or its cutoff (LP, HP: lp set) in Hz */
static void mix_flt_text(uint32_t v, char *t, int type)
{
    t[0] = 0;
    if (v == MIX_FLT_OFF) {
        text_cat(t, "OFF");
        return;
    }
    char hz[8];
    if (type)
        text_cat(t, v < MIX_FLT_OFF ? "LP " : "HP ");
    hz_text(8.1757989f * fm_exp2f(mix_cutoff(v) * (1.0f / 12.0f)), hz);
    text_cat(t, hz);
}

/* SEL a third time, FILTER: K1 the selected track's filter (centre off; left LP, its cutoff down; right HP, up),
 * K2 its RESONANCE. As on its bus: after its envelope and fader, before PAN and the effect */
static void mix_flt_turn(uint32_t index, int32_t e)
{
    char a[20], t[12];
    if (index > 1u)
        return;
    static uint32_t off_at;                  /* (FILTER came to OFF turning: it rests there while it keeps turning) */
    const uint32_t now = plat_ms() | 1u;
    uint8_t *v = index ? &set.mix_res[track_sel] : &set.mix_flt[track_sel];
    const int32_t was = *v;
    if (!index && was == (int32_t)MIX_FLT_OFF && off_at && now - off_at < MIX_FLT_REST) {
        off_at = now;                        /* (a moment's rest at the centre, from LP on to HP and back) */
        return;
    }
    *v = (uint8_t)clamp(was + e, 0, 100);
    if (!index && was != (int32_t)MIX_FLT_OFF && (was < (int32_t)MIX_FLT_OFF) != (*v < MIX_FLT_OFF))
        *v = MIX_FLT_OFF;                    /* (from LP to HP: through OFF) */
    if (!index)
        off_at = *v == MIX_FLT_OFF && was != (int32_t)MIX_FLT_OFF ? now : 0u;
    set_dirty = 1;
    a[0] = 0;
    text_cat(a, index ? "RESONANCE " : "FILTER ");
    text_cat(a, TRACK_NAME[track_sel]);
    if (index)
        int_text(*v, t);
    else
        mix_flt_text(*v, t, 1);
    app_say(a, t);
}

static uint32_t sc_index(uint32_t i)
{
    if (i == 3u) return active_page == PAGE_SC ? SC_RELEASE : SC_DEPTH;
    return active_page == PAGE_SC ? i : i + 3u;
}

static void sc_text(uint32_t q, int32_t v, char *s)
{
    s[0] = 0;
    if (q == SC_SOURCE) {
        text_cat(s, v ? TRACK_NAME[v - 1] : "OFF");
        return;
    }
    if (q == SC_THRESHOLD) v -= 60;
    if (q == SC_ATTACK) v++;
    if (q == SC_RELEASE) v = (v + 1) * 10;
    int_text(v, s);
    text_cat(s, q == SC_RATIO ? ":1" : q == SC_DEPTH ? "%" : q == SC_THRESHOLD ? " DB" : " MS");
}

static void sidechain_turn(uint32_t index, int32_t delta)
{
    const unsigned q = sc_index(index);
    const uint32_t f = plat_lock();
    uint8_t *p = &seq.pat.sc[track_sel].knob[q];
    const int32_t v = clamp(*p + delta, q == SC_RATIO, sc_max(q));
    if (*p != v) {
        *p = (uint8_t)v;
        seq.edits++;
    }
    plat_unlock(f);
    char s[16];
    sc_text(q, v, s);
    app_say(PARAM_NAME[active_page][index], s);
}
