/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The dials: a knob's value as a dial (its ring, its hint, its lock), the knobs' row, a knob's
 * own redraw while it settles, the pages' tabs.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* A small dial strip: its own redraw while a value settles, with no audio-rate or full-screen animation. */
static const int8_t DIAL_POINT[49][2] = {
    {-90,90},
    {-98,81},
    {-106,71},
    {-112,60},
    {-117,49},
    {-122,37},
    {-125,25},
    {-126,12},
    {-127,0},
    {-126,-12},
    {-125,-25},
    {-122,-37},
    {-117,-49},
    {-112,-60},
    {-106,-71},
    {-98,-81},
    {-90,-90},
    {-81,-98},
    {-71,-106},
    {-60,-112},
    {-49,-117},
    {-37,-122},
    {-25,-125},
    {-12,-126},
    {0,-127},
    {12,-126},
    {25,-125},
    {37,-122},
    {49,-117},
    {60,-112},
    {71,-106},
    {81,-98},
    {90,-90},
    {98,-81},
    {106,-71},
    {112,-60},
    {117,-49},
    {122,-37},
    {125,-25},
    {126,-12},
    {127,0},
    {126,12},
    {125,25},
    {122,37},
    {117,49},
    {112,60},
    {106,71},
    {98,81},
    {90,90}
};
static int32_t param_frac(uint32_t page, uint32_t i, int32_t v)   /* a page's knob's value, 0..25600 */
{
    int32_t max = 100;
    if (v < 0 || v == GRAV_AUTO) return 0;
    if (page == PAGE_SOUND) {
        grav_control_info_t info;
        if (knob_info(engine_shown(), sound_page_shown() - 1u, i, &info)) max = info.max;
    } else if (page == PAGE_MOD && i == 2) { v = (int32_t)lfo_destination(v); max = 3; }
    else if (page == PAGE_FILTER && i == 2) max = FLT_KNOB_TYPES - 1;   /* TYPE (0.72: with the models) */
    else if (page == PAGE_CHARACTER && i == 1) max = PRESET_CHR_TYPES - 1;   /* (0.71) TYPE */
    else if (page == PAGE_SUB && i) max = i == 1 ? PRESET_SUB_WAVES - 1 : PRESET_SUB_OCTS - 1;   /* WAVE, OCTAVE */
    else if (page == PAGE_UNISON && i == 0) max = PRESET_UNISONS - 1;   /* (0.72) UNISON */
    else if (page == PAGE_ENV_2 && i == 1) max = PRESET_CURVES - 1;   /* (0.58) CURVE */
    else if (page == PAGE_ENV_2 && i == 2) max = PRESET_RANGES - 1;   /* (0.59) RANGE */
    else if (page == PAGE_FX_TAPE && i == 0) { v = fx_quality; max = GRAV_FX_QUALITIES - 1; }
    else if (page == PAGE_FX_ECHO && i == 1) max = GRAV_ECHO_TIMES - 1;
    else if (page == PAGE_OUTPUT && SYNTH_IS_DRUM(track_sel) && i == 2) max = 1;
    return clamp(v, 0, max) * 25600 / max;
}

static const char *dial_hint(uint32_t page, uint32_t i)
{
    if (page == PAGE_SOUND) {
        const uint32_t e = engine_shown();
        grav_control_info_t info;
        if (!knob_info(e, sound_page_shown() - 1u, i, &info)) return "";
        if (grav_controls_fm(e)) return "DX";
        if ((e == GRAV_ENGINE_WAVESHAPING && info.offset == 0) ||
            (e == GRAV_ENGINE_GRAIN && info.offset >= 3) ||
            (e == GRAV_ENGINE_BASS_DRUM && info.offset >= 3) || e == GRAV_ENGINE_SNARE_DRUM || e == GRAV_ENGINE_HI_HAT ||
            (e == GRAV_ENGINE_PHASE_DISTORTION && (info.offset == 1 || info.offset == 2))) return "AUX";
        if (e == GRAV_ENGINE_SPEECH) return "WORDS";
        if (e == GRAV_ENGINE_CHIPTUNE && (info.offset == 3 || info.offset == 4)) return "CLOCK";
        if (e == GRAV_ENGINE_PARTICLE && info.offset == 2) return "DIFFUSE";
        return info.kind == GC_BOOL || info.kind == GC_STEP ? "" : "%";
    }
    if ((page == PAGE_OUTPUT && !SYNTH_IS_DRUM(track_sel) && i == 0) ||
        (page == PAGE_OSC && SYNTH_IS_DRUM(track_sel) && i == 0)) return "st";
    if (page == PAGE_FILTER)          /* CUTOFF in Hz; RESONANCE, TYPE as they are */
        return i == 0 ? "Hz" : "";
    if (page == PAGE_CLICK)           /* (0.60) CLICK, COLOR in Hz */
        return i == 1 ? "Hz" : "%";
    if (page == PAGE_FLT_MOD)
        return i ? "%" : "";
    if (page == PAGE_CHARACTER)       /* (0.71) DRIVE, DRIFT in %; TYPE as it is */
        return i == 1 ? "" : "%";
    if (page == PAGE_SUB)             /* LEVEL in %, OCTAVE in octaves; WAVE as it is */
        return i == 0 ? "%" : i == 2 ? "oct" : "";
    if (page == PAGE_UNISON)          /* (0.72) UNISON in voices; DETUNE, SPREAD in % */
        return i == 0 ? "" : "%";
    if (page == PAGE_ENV)             /* (0.59) ATTACK, DECAY, RELEASE in ms */
        return "ms";
    if (page == PAGE_ENV_2)           /* (0.58) SUSTAIN, CURVE; 0.59 RANGE */
        return i == 0 ? "%" : "";
    if ((page == PAGE_OUTPUT && SYNTH_IS_DRUM(track_sel) && i == 2) ||
        (page == PAGE_MOD && i == 2) || (page == PAGE_FX_TAPE && i == 0) ||
        (page == PAGE_FX_ECHO && i == 1)) return "";
    return "%";
}

/* a ring of radius r about (cx, cy), pixel by pixel (midpoint circle) */
static void dial_ring(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t x = r, y = 0, err = 1 - r;
    while (x >= y) {
        cv_pset(cx + x, cy + y, c); cv_pset(cx - x, cy + y, c); cv_pset(cx + x, cy - y, c); cv_pset(cx - x, cy - y, c);
        cv_pset(cx + y, cy + x, c); cv_pset(cx - y, cy + x, c); cv_pset(cx + y, cy - x, c); cv_pset(cx - y, cy - x, c);
        y++;
        if (err < 0)
            err += 2 * y + 1;
        else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

/* A knob of the page (K1..K4): its name, its value as text, where its pointer goes (0..25600), whether it
 * starts from the middle, a mode under it when that says something (AUX, WORDS, DX). The same on every page: the
 * sound's, MOD, ENV, the effect's; SEQ's TEMPO, SWING, LENGTH (a step held: its NOTE, VELOCITY, LENGTH); GLO's. */
#define KNOB_AUTO (-1)                       /* a ring alone: AUTO, Plaits' own value */
#define KNOB_NONE (-3)                       /* nothing there (a page with fewer than three) */
typedef struct {
    const char *name;
    char value[16];
    int32_t frac;
    uint8_t centred;
    uint8_t inherit;                     /* (SEQ's SWING) the pattern's, not the track's own: its value grey; (1.7) the
                                          * mixer's: the track's own, a lock on every step over it */
    uint8_t locked;                      /* LOCK mode: the value the step held locks it to */
    const char *hint;
} knob_t;

static void knob_page(uint32_t page, uint32_t i, knob_t *k)
{
    k->hint = "";
    k->centred = 0;
    k->inherit = 0;
    k->value[0] = 0;
    if (page == PAGE_HOME || page == PAGE_TEMPO) {   /* (0.36.2: TEMPO's page, HOME's next, the same) */
        static const char *const HELD[3] = {"NOTE", "VELOCITY", "DURATION"};   /* (0.48: not LENGTH, the
                                                                                 * track's) */
        if (ui.step_held >= 0) {
            const seq_step_t *st = &TRK.step[(uint32_t)ui.step_held];
            k->name = HELD[i];
            if (i == 0u) {
                chord_text(st, k->value);
                k->frac = (int32_t)st->note[0] * 25600 / 127;
            } else if (i == 1u) {
                int_text(st->vel, k->value);
                k->frac = ((int32_t)st->vel - 1) * 25600 / 126;
            } else {
                int_text(st->len, k->value);
                k->frac = ((int32_t)st->len - 1) * 25600 / ((int32_t)SEQ_STEPS - 1);
            }
        } else {
            const int32_t bpm = (int32_t)seq_bpm(&seq);
            k->name = PARAM_NAME[PAGE_HOME][i];
            if (i == 0u) {
                int_text(bpm, k->value);
                k->frac = clamp(bpm - (int32_t)SEQ_BPM_MIN, 0, SEQ_BPM_MAX - SEQ_BPM_MIN) * 25600 /
                          (int32_t)(SEQ_BPM_MAX - SEQ_BPM_MIN);
                if (part_own(PART_TEMPO))    /* (1.3: a demo's, or PATTERN's TEMPO) */
                    k->hint = "PATTERN'S";
            } else if (i == 1u) {            /* the selected track's (grey: the pattern's) */
                const int32_t sw = (int32_t)seq_track_swing(&seq.pat, track_sel);
                int_text(sw, k->value);
                text_cat(k->value, "%");
                k->inherit = !TRK.swing;
                k->frac = (sw - (int32_t)SEQ_SWING_MIN) * 25600 / (int32_t)(SEQ_SWING_MAX - SEQ_SWING_MIN);
            } else {
                int_text(TRK.length, k->value);
                k->frac = ((int32_t)TRK.length - 1) * 25600 / ((int32_t)SEQ_STEPS - 1);
            }
        }
        return;
    }
    if (IS_ARP_PAGE(page)) {          /* the selected track's arp (a drum track has none) */
        const uint32_t t = track_sel;
        k->name = PARAM_NAME[page][i];
        if (SYNTH_IS_DRUM(t) || (page == PAGE_ARP_2 && i == 2u)) {
            k->frac = KNOB_NONE;
            return;
        }
        if (page == PAGE_KEYS) {             /* (1.12) grey: ROOT with no SCALE, a CHORD of more notes than VOICES */
            text_cat(k->value, i == 0u ? pitch_name((int32_t)scale_root()) : i == 1u ? SCALE_NAME[scale_type()] :
                                                                                       CHORD_NAME[chord_type(t)]);
            k->frac = i == 0u ? (int32_t)scale_root() * 25600 / 11 : i == 1u ? (int32_t)scale_type() * 25600 / (int32_t)(SCALES - 1u) :
                                                                        (int32_t)chord_type(t) * 25600 / (CH_N - 1);
            k->inherit = i == 0u ? !scale_type() : i == 2u && chord_short(t);
            return;
        }
        if (page == PAGE_ARP) {
            if (i == 0u) {
                text_cat(k->value, ARP_MODE_NAME[arp_mode(t)]);
                k->frac = (int32_t)arp_mode(t) * 25600 / (int32_t)(SEQ_ARP_MODES - 1u);
            } else if (i == 1u) {
                text_cat(k->value, grav_echo_time_name(arp_rate(t)));
                k->frac = (int32_t)arp_rate(t) * 25600 / (int32_t)(GRAV_ECHO_TIMES - 1u);
            } else {
                int_text((int32_t)arp_octaves(t), k->value);
                k->frac = ((int32_t)arp_octaves(t) - 1) * 25600 / 3;
            }
        } else if (i == 0u) {
            int_text((int32_t)arp_gate(t), k->value);
            text_cat(k->value, "%");
            k->frac = ((int32_t)arp_gate(t) - 5) * 25600 / 95;
        } else {
            text_cat(k->value, arp_hold(t) ? "ON" : "OFF");
            k->frac = arp_hold(t) ? 25600 : 0;
        }
        return;
    }
    if ((page == PAGE_MOD || IS_ENV_PAGE(page)) && SYNTH_IS_DRUM(track_sel)) {   /* none */
        k->name = PARAM_NAME[page][i];
        k->frac = KNOB_NONE;
        return;
    }
    if (IS_SC_PAGE(page)) {
        const unsigned q = sc_index(i);
        const int v = seq.pat.sc[track_sel].knob[q], lo = q == SC_RATIO;
        k->name = PARAM_NAME[page][i];
        sc_text(q, v, k->value);
        k->frac = (v - lo) * 25600 / ((int)sc_max(q) - lo);
        return;
    }
    if (IS_BUS_KNOB(page, i)) {       /* (1.4) */
        const uint32_t q = bus_index(page, i), v = bus_knob[q];
        k->name = PARAM_NAME[page][i];
        bus_text(q, v, k->value);
        k->frac = (int32_t)(v * 25600u / bus_max(q));
        k->centred = q >= BUS_LOW && q <= BUS_HIGH;
        return;
    }
    if (page == PAGE_MIXER) {         /* the selected track's VOL and SEND, the effect's RETURN */
        const int32_t v = i == 0u ? set.vol[track_sel] : i == 1u ? set.send[track_sel] : fx_params[FX_HALL];
        k->name = PARAM_NAME[PAGE_MIXER][i];
        int_text(v, k->value);
        if (i)
            text_cat(k->value, "%");
        k->frac = v * 256;
        return;
    }
    if (page == PAGE_MIX_FLT) {       /* the selected track's FILTER, RESONANCE; K3 none */
        k->name = PARAM_NAME[PAGE_MIX_FLT][i];
        if (i > 1u) {
            k->frac = KNOB_NONE;
            return;
        }
        const uint32_t v = i ? set.mix_res[track_sel] : set.mix_flt[track_sel];
        if (i)
            int_text((int32_t)v, k->value);
        else
            mix_flt_text(v, k->value, 1);
        k->frac = (int32_t)v * 256;
        k->centred = !i;
        return;
    }
    if (page == PAGE_PAN) {           /* the selected track's PAN; (0.62) a synth track's WIDTH; K3 none */
        k->name = PARAM_NAME[PAGE_PAN][i];
        if (i == 1u && track_sel < SYNTH_S_TRACKS) {
            const uint32_t w = set.width[track_sel];
            if (w) {
                int_text((int32_t)w, k->value);
                text_cat(k->value, "%");
            } else
                text_cat(k->value, "OFF");
            k->frac = (int32_t)w * 256;
            return;
        }
        if (i) {
            k->frac = KNOB_NONE;
            return;
        }
        pan_text(set.pan[track_sel], k->value);
        k->frac = (int32_t)set.pan[track_sel] * 256;
        k->centred = 1;
        return;
    }
    if (page == PAGE_SCREEN) {        /* THEME, SKY */
        k->name = PARAM_NAME[PAGE_SCREEN][i];
        if (i == 1u) {
            text_cat(k->value, SKY_NAME[set.sky]);
            k->frac = set.sky == SKY_DAY ? 0 : 25600;
            return;
        }
        if (i) {                             /* (K3 nothing; SHOW in 0.44..1.13) */
            k->frac = KNOB_NONE;
            return;
        }
        text_cat(k->value, PALETTES[theme_palette()].name);
        k->frac = (int32_t)theme_at() * 25600 / (int32_t)(THEMES - 1u);
        return;
    }
    if (page == PAGE_USB || page == PAGE_DEMOS || page == PAGE_BLE || page == PAGE_LINK ||
        page == PAGE_BT_AUDIO) {             /* (0.42; 0.45: no
                                              * knob; DEMOS' K1, BT's, LINK's: no dial) */
        k->name = PARAM_NAME[page][i];
        k->frac = KNOB_NONE;
        return;
    }
    if (page == PAGE_MIDI) {
        k->name = PARAM_NAME[PAGE_MIDI][i];
        if (i == 0u) {
            channel_text(set.midi_ch[track_sel], k->value);
            k->frac = (int32_t)set.midi_ch[track_sel] * 25600 / 16;
        } else if (i == 1u) {
            text_cat(k->value, MIDI_IN_NAME[set.midi_in]);
            k->frac = set.midi_in == MIDI_IN_CHANNELS ? 25600 : 0;
        } else {
            text_cat(k->value, CLOCK_NAME[set.midi_clock]);
            k->frac = (int32_t)set.midi_clock * 25600 / CLOCK_BOTH;
        }
        return;
    }
    if (page == PAGE_GLO) {
        k->name = PARAM_NAME[PAGE_GLO][i];
        if (i == 0u) {
            const uint32_t voices = SYNTH_IS_DRUM(track_sel) ? 1u : set.trk_voices[track_sel];
            text_cat(k->value, track_voices_text(track_sel));
            k->frac = (int32_t)voices * 25600 / (int32_t)SYNTH_POLY_VOICES;
        } else if (i == 1u) {
            text_cat(k->value, set.velocity_off ? "OFF" : "ON");
            k->frac = set.velocity_off ? 0 : 25600;
        } else if (i == 3u) {
            text_cat(k->value, quant_off() ? "OFF" : "ON");
            k->frac = quant_off() ? 0 : 25600;
        } else {
            text_cat(k->value, METRO_NAME[set.metro]);
            k->frac = set.metro == METRO_OFF ? 0 : set.metro == METRO_REC ? 12800 : 25600;
        }
        return;
    }
    const int32_t v = param_value(page, i);
    k->name = param_name(page, i);
    if (v < 0) {
        k->frac = KNOB_NONE;
        return;
    }
    param_text(page, i, v, k->value);
    k->centred = (uint8_t)param_centred(page, i);
    k->hint = dial_hint(page, i);
    if (k->hint[0] == '%' && !k->hint[1])    /* (a percentage goes without saying) */
        k->hint = "";
    k->frac = v == GRAV_AUTO ? KNOB_AUTO : param_frac(page, i, v);
}

/* (0.62) SEQ held, no step: the pattern's locks shown (on every step) */
static int seq_all_shown(void)
{
    return !ui.lock_held && ui.step_held < 0 && ui.seq_down;
}

/* a lock a knob shows: the step held's, or (0.62) the pattern's under it, or SEQ held, the pattern's; -1 none */
static int lock_shown(uint32_t t, uint32_t p)
{
    const int step = ui.step_mode && ui.lock_held;
    if (t != track_sel || (!step && !seq_all_shown()))
        return -1;
    const int v = step ? seq_lock_get(&seq.pat, t, lock_first(), p) : -1;
    return v >= 0 ? v : seq_lock_get(&seq.pat, t, SEQ_STEP_ALL, p);
}

/* (1.7) while the pattern plays, its lock of a track's knob on every step (over the track's own value); -1 none */
static int lock_over(uint32_t t, uint32_t p)
{
    return seq.playing ? seq_lock_get(&seq.pat, t, SEQ_STEP_ALL, p) : -1;
}

/* the lock a mixer's strip shows: the selected track's step held's, or (1.7) any track's on every step while the
 * pattern plays (FILTER said OFF under one); -1 none */
static int mix_lock(uint32_t t, uint32_t p)
{
    const int v = lock_shown(t, p);
    return v >= 0 ? v : lock_over(t, p);
}

/* the mixer's strips: a track's own value, or the lock over it, with its mark at mx, my */
static int32_t mix_shown(uint32_t t, uint32_t p, int32_t own, int32_t mx, int32_t my)
{
    const int v = mix_lock(t, p);
    if (v < 0)
        return own;
    cv_rect(mx, my, 3, 3, C_HI);
    return v;
}

/* (1.2) a step held and EDIT: the step's own, MICRO, RATCHET, COND, SLIDE */
static void step_own_knob(uint32_t i, knob_t *k)
{
    const uint32_t s = ui.step_held >= 0 ? (uint32_t)ui.step_held : lock_first();
    uint32_t n;
    const int32_t micro = seq_lock_time(&seq.pat, track_sel, s, &n);
    *k = (knob_t){.hint = ""};
    if (i == 0u) {
        k->name = "MICRO";
        k->centred = 1;
        k->locked = micro != 0;
        micro_text(micro, k->value);
        k->frac = (micro + SEQ_MICRO_MAX) * 25600 / (2 * SEQ_MICRO_MAX);
    } else if (i == 1u) {
        k->name = "RATCHET";
        k->locked = n > 1u;
        ratchet_text(n, k->value);
        k->frac = (int32_t)ratchet_index(n) * 25600 / ((int32_t)sizeof RATCHETS - 1);
    } else if (i == 2u) {
        const int c = seq_lock_get(&seq.pat, track_sel, s, SEQ_LK_COND);
        k->name = "COND";
        k->centred = 1;
        k->locked = c > 0;
        seq_cond_text(c > 0 ? (uint32_t)c : 0u, k->value);
        const int32_t at = cond_index(c);
        k->frac = 12800 + (at < 0 ? at * 12800 / (int32_t)SEQ_COND_PROB :
                                    at * 12800 / (int32_t)(SEQ_COND_MAX - SEQ_COND_PROB));
    } else {
        const int v = seq_lock_get(&seq.pat, track_sel, s, SEQ_LK_SLIDE);
        k->name = "SLIDE";
        k->locked = v > 0;
        if (v > 0)
            int_text(v, k->value);
        else
            text_cat(k->value, "OFF");
        k->frac = v > 0 ? v * 25600 / (int32_t)SEQ_SLIDE_MAX : 0;
    }
}

static void song_knob(uint32_t i, knob_t *k)   /* (1.5) SONG's: the row's under the cursor; at END, none but AT END */
{
    const int row = song.at < song.s.n;
    const song_row_t *r = &song.s.row[song.at % SONG_ROWS];
    *k = (knob_t){.name = PARAM_NAME[PAGE_SONG][i], .hint = ""};
    if (i == 2u) {
        text_cat(k->value, song.s.stop ? "STOP" : "LOOP");
        k->frac = song.s.stop ? 25600 : 0;
    } else if (!row)
        text_cat(k->value, i == 3u ? "END" : "--");
    else {
        const int32_t v = i == 0u ? r->pattern : i == 1u ? r->reps - 1 : song.at;
        const int32_t top = i == 0u ? (int32_t)BANK_PATTERNS - 1 : i == 1u ? (int32_t)SONG_REPS - 1 : song.s.n - 1;
        text_num(k->value, i == 1u ? "X" : i == 3u ? "ROW " : "", v + 1);
        k->frac = top ? v * 25600 / top : 0;
    }
}

/* a knob as the page shows it: its own value; a step held that can lock (0.53: step mode; LOCK mode until 0.52), the
 * step's lock of it (marked locked) */
static void knob_get(uint32_t i, knob_t *k)
{
    uint32_t page, slot;
    if (step_own_down()) {
        step_own_knob(i, k);
        return;
    }
    if (active_page == PAGE_PATTERN) {       /* (1.3) */
        const int its = part_own(i), all = i == PART_EFFECT && part_own(PART_MASTER);   /* (1.7: MASTER, GLUE, EQ too) */
        *k = (knob_t){.name = PART_NAME[i], .frac = !its && !all ? 0 : i == PART_EFFECT && !all ? 12800 : 25600, .inherit = (uint8_t)!(its || all), .hint = ""};
        text_cat(k->value, all ? "+MASTER" : its ? "OWN" : "SONG");
        return;
    }
    if (active_page == PAGE_SONG) {          /* (1.5) */
        song_knob(i, k);
        return;
    }
    if (active_page == PAGE_RANDOM) {        /* (1.2) */
        *k = (knob_t){.name = random_name(i), .hint = ""};
        int_text(i == 3u ? rnd.roll : (int32_t)random_amount(i), k->value);
        if (i < 3u)
            text_cat(k->value, "%");
        k->frac = i == 3u ? (rnd.roll - 1) * 25600 / 98 : (int32_t)random_amount(i) * 256;
        return;
    }
    if (active_page == PAGE_EUCLID) {        /* (1.11) */
        const uint32_t v = euclid_value(i), most = euclid_most(i), least = i == EU_STEPS;
        *k = (knob_t){.name = EUCLID_NAME[i], .hint = ""};
        int_text((int32_t)v, k->value);
        if (i == EU_ACCENT)
            text_cat(k->value, "%");
        k->frac = most > least ? (int32_t)((v - least) * 25600u / (most - least)) : 0;
        return;
    }
    knob_address(i, &page, &slot);
    if (i == 3u && (page == PAGE_TEMPO || page == PAGE_HOME)) {
        const uint32_t speed = seq.pat.speed >> (2u * track_sel) & 3u;
        *k = (knob_t){.name = "SPEED", .frac = (int32_t)speed * 25600 / 3, .hint = ""};
        text_cat(k->value, SPEED_NAME[speed]);
        return;
    }
    if (i == 3u && op_selector()) {
        *k = (knob_t){.name = "OP", .frac = ui.fm_op[track_sel] * 5120, .hint = "SELECT"};
        int_text(ui.fm_op[track_sel] + 1, k->value);
        return;
    }
    knob_page(page, slot, k);
    if (i == 3u && (active_page == PAGE_FX_TAPE || active_page == PAGE_FX_ECHO))
        k->name = "HALL";
    if (i == 3u && active_page == PAGE_CHARACTER)   /* (0.71) SUB's LEVEL */
        k->name = "SUB";
    if (i == 0u && page == PAGE_UNISON && !SYNTH_IS_DRUM(track_sel) &&
        param_value(page, 0) + 1 > (int32_t)set.trk_voices[track_sel])
        k->inherit = 1;                      /* (0.72) more than the track's VOICES: grey (as many as it has) */
    k->locked = 0;
    const int p = lock_param(page, slot);
    if (p < 0 || k->frac < 0)
        return;
    const int v = lock_shown(track_sel, (uint32_t)p);
    if (v < 0) {
        if (IS_MIXER_PAGE(active_page) && lock_over(track_sel, (uint32_t)p) >= 0)
            k->inherit = 1;
        return;
    }
    k->locked = 1;
    k->frac = p == SEQ_LK_FLT_TYPE || p == SEQ_LK_CURVE || p == SEQ_LK_RANGE ? v * 25600 / lock_top((uint32_t)p)
                                                                              : v * 256;
    k->value[0] = 0;
    if (page == PAGE_PAN)
        pan_text((uint32_t)v, k->value);
    else if (page == PAGE_MIX_FLT && !slot)
        mix_flt_text((uint32_t)v, k->value, 1);
    else if (page == PAGE_MIX_FLT)
        int_text(v, k->value);
    else if (page == PAGE_MIXER) {
        int_text(v, k->value);
        if (slot)
            text_cat(k->value, "%");
    } else
        param_text(page, slot, v, k->value);
}

static int32_t dial_target(uint32_t i)
{
    knob_t k;
    knob_get(i, &k);
    return k.frac >= 0 ? k.frac : 0;
}

static uint32_t dial_count(void)
{
    uint32_t page, slot;
    if (step_own_down() || IS_VARY_PAGE(active_page) || active_page == PAGE_PATTERN ||
        active_page == PAGE_SONG)
        return 4u;
    if (active_page == PAGE_SOUND) {
        grav_control_info_t info;
        return op_selector() || knob_info(engine_shown(), sound_page_shown() - 1u, 3, &info) ? 4u : 3u;
    }
    if (active_page == PAGE_TEMPO || (active_page == PAGE_HOME && ui.step_mode))
        return ui.step_held < 0 ? 4u : 3u;
    return active_page == PAGE_GLO || IS_SC_PAGE(active_page) || IS_BUS_KNOB(active_page, 3u) || fourth_target(active_page, &page, &slot) ? 4u : 3u;
}

static void dials_sync(void)
{
    const uint32_t count = dial_count();
    const uint32_t id = 1u + ((count - 3u) << 31) + ((uint32_t)active_page << 24) + ((uint32_t)track_sel << 16) +
                        ((uint32_t)sound_page_shown() << 8) + engine_shown() + ((uint32_t)!!sound_shown() << 7) +
                        ((uint32_t)step_own_down() << 23);
    if (ui.dial_id == id) return;
    ui.dial_id = id;
    ui.dial_dirty = ui.dial_hot = ui.dial_next = 0;
    for (uint32_t i = 0; i < count; i++) ui.dial_q8[i] = dial_target(i);
    ui.dial_at = plat_ms();
}

#include "curves.c"

/* the knobs' row on this page: its top, its height (a knob redraws alone in its tile) and the knobs'
 * radius. (SEQ's are small, in the bottom band: draw_chips) */
static int32_t knob_row(int32_t *h, int32_t *r)
{
    if (curve_page()) { *h = 56; *r = 10; return 88; }
    *h = active_page == PAGE_GLO || active_page == PAGE_MIDI || active_page == PAGE_USB || active_page == PAGE_SCREEN ||
         active_page == PAGE_DEMOS || active_page == PAGE_BLE || active_page == PAGE_LINK || active_page == PAGE_PATTERN ||
         active_page == PAGE_BT_AUDIO ? 84 : 96;
    *r = 17;
    return 46;
}

/* how much a knob grows while it is turned, in pixels: at once to the full, back over 200 ms once let be */
static uint32_t knob_since(uint32_t i)       /* since knob i was last turned, ms (never: a long while) */
{
    return ui.turned_at[EN_K1 + i] ? plat_ms() - ui.turned_at[EN_K1 + i] : 0xFFFFFFFFu;
}

static int32_t knob_grow(uint32_t i, int32_t full)
{
    const uint32_t t = knob_since(i);
    return t < 250u ? full : t < 450u ? full * (int32_t)(450u - t) / 200 : 0;
}

/* a knob's face at (x, y), its ring rr: the scale's nine ticks from rr + t0 to rr + t1 (lighter up to the value; a
 * centred one's middle tick longer), the ring, the pointer where the value has eased to (two pixels wide), the centre */
static void dial_face(int32_t x, int32_t y, int32_t rr, const knob_t *k, uint32_t i, int hot, int32_t t0, int32_t t1)
{
    const int set_v = k->frac >= 0;
    const uint32_t progress = (uint32_t)clamp(ui.dial_q8[i], 0, 25600) * 48u;
    const uint32_t at = progress / 25600u, fraction = progress % 25600u;
    for (uint32_t j = 0; j <= 48; j += 6) {   /* the scale: lighter up to the value (from the middle if centred) */
        const int lit = set_v && (k->centred ? (j >= (at < 24 ? at : 24) && j <= (at < 24 ? 24 : at)) : j <= at);
        const int32_t r0 = rr + t0, r1 = k->centred && j == 24 ? rr + t1 + 2 : rr + t1;
        cv_line(x + DIAL_POINT[j][0] * r0 / 127, y + DIAL_POINT[j][1] * r0 / 127,
                x + DIAL_POINT[j][0] * r1 / 127, y + DIAL_POINT[j][1] * r1 / 127, lit ? C_GRAY : C_LINE);
    }
    dial_ring(x, y, rr, hot ? C_HI : C_DIM);
    if (set_v) {
        const int start = k->centred && at > 24 ? 24 : k->centred ? (int)at : 0;
        const int end = k->centred && at < 24 ? 24 : (int)at;
        for (int j = start; j < end; ++j)
            cv_line(x + DIAL_POINT[j][0] * rr / 127, y + DIAL_POINT[j][1] * rr / 127,
                    x + DIAL_POINT[j+1][0] * rr / 127, y + DIAL_POINT[j+1][1] * rr / 127,
                    hot || k->locked ? C_HI : C_AMB);
    }
    if (set_v) {                         /* the pointer, where the value has eased to; two pixels wide */
        const uint32_t next = at < 48 ? at + 1 : at;
        const int32_t dx = (DIAL_POINT[at][0] * (int32_t)(25600u - fraction) +
                            DIAL_POINT[next][0] * (int32_t)fraction) / 25600;
        const int32_t dy = (DIAL_POINT[at][1] * (int32_t)(25600u - fraction) +
                            DIAL_POINT[next][1] * (int32_t)fraction) / 25600;
        const uint16_t c = hot ? C_HI : C_WHITE;
        const int32_t ox = dy > dx ? (dy > -dx ? 1 : 0) : (dy < -dx ? 1 : 0), oy = 1 - ox;
        cv_line(x + dx * 3 / 127, y + dy * 3 / 127, x + dx * (rr - 3) / 127, y + dy * (rr - 3) / 127, c);
        cv_line(x + ox + dx * 3 / 127, y + oy + dy * 3 / 127, x + ox + dx * (rr - 3) / 127,
                y + oy + dy * (rr - 3) / 127, c);
    }
    cv_rect(x - 1, y - 1, 2, 2, C_DIM);
}

/* K1..K4 as knobs, in the manner of the Octatrack's: a thin ring, nine ticks over its 270 degrees (lighter up to
 * the value; a centred one's middle tick longer), a pointer easing to the value; the name above, the value under,
 * a mode under that when it says something. Grey and white; the knob being turned grows a little and takes the
 * theme's colour, then settles back. Each in a 60- or 80-wide tile of the row: animate_dials redraws one a frame. */
static void draw_dials(int32_t y0, uint32_t mask, int32_t xoffset)
{
    int32_t h, r;
    knob_row(&h, &r);
    const int32_t full = r == 10 ? 1 : 3, cy0 = r == 10 ? 26 : 17 + r + 5 + full;   /* (room above for a grown knob's ticks) */
    (void)h;
    dials_sync();
    ui.dial_hot &= (uint8_t)~mask;
    ui.dial_dirty &= (uint8_t)~mask;
    const uint32_t count = dial_count();
    const int32_t width = count == 4 ? 60 : 80;
    for (uint32_t i = 0; i < count; i++) {
        if (!(mask & 1u << i))
            continue;
        knob_t k;
        knob_get(i, &k);
        if (k.frac == KNOB_NONE)
            continue;
        const int32_t x = width / 2 + (int32_t)i * width - xoffset, y = y0 + cy0;
        const int hot = knob_since(i) < 450u;
        ui.dial_hot |= (uint8_t)(hot << i);
        const felucca_font_t *label = text_w(&FONT_XS, k.name) <= width - 6 ? &FONT_XS : &FONT_T;
        cv_text(x - text_w(label, k.name) / 2, y0, label, k.name, hot || k.locked ? C_HI : C_GRAY);
        if (k.locked)                        /* locked: a mark before its name */
            cv_rect(x - text_w(label, k.name) / 2 - 5, y0 + 5, 3, 3, C_HI);
        dial_face(x, y, r + knob_grow(i, full), &k, i, hot, full, full + 2);
        if (r == 10 && k.hint[0])   /* ENV and FILTER: up to five digits plus ms or Hz */
            text_cat(k.value, k.hint);
        const felucca_font_t *font = text_w(&FONT_S, k.value) <= width - 4 ? &FONT_S :
                                     text_w(&FONT_XS, k.value) <= width - 2 ? &FONT_XS : &FONT_T;
        cv_text(x - text_w(font, k.value) / 2, y + r + (r == 10 ? 2 : 6), font, k.value,
                k.locked ? C_HI : k.frac < 0 || (k.inherit && active_page == PAGE_PATTERN) ? C_GRAY : C_WHITE);
        if (r != 10 && k.hint[0])
            cv_text(x - text_w(&FONT_T, k.hint) / 2, y + r + 24, &FONT_T, k.hint, C_DIM);
    }
}

/* SEQ's knobs (TEMPO, SWING, LENGTH; a step held: its NOTE, VELOCITY, LENGTH), small, in the bottom band's first
 * CHIP_H rows. Four controls use narrow meters below the values to leave space for text. */
#define CHIP_Y 2                             /* (in the bottom band) */
#define CHIP_H 38
static void draw_chips(int32_t y0, uint32_t mask, int32_t xoffset)
{
    dials_sync();
    ui.dial_hot &= (uint8_t)~mask;
    ui.dial_dirty &= (uint8_t)~mask;
    const uint32_t count = dial_count();
    const int32_t width = count == 4 ? 60 : 80;
    for (uint32_t i = 0; i < count; i++) {
        if (!(mask & 1u << i))
            continue;
        knob_t k;
        knob_get(i, &k);
        if (k.frac == KNOB_NONE)             /* (0.34: none, as ARP 2's K3) */
            continue;
        const int32_t x = (count == 4 ? width / 2 : 18) + (int32_t)i * width - xoffset, y = y0 + 19;
        const int hot = knob_since(i) < 450u;
        ui.dial_hot |= (uint8_t)(hot << i);
        if (count == 4) {
            const felucca_font_t *font = text_w(&FONT_S, k.value) <= 56 ? &FONT_S :
                                         text_w(&FONT_XS, k.value) <= 58 ? &FONT_XS : &FONT_T;
            cv_text(x - text_w(&FONT_T, k.name) / 2, y0 + 1, &FONT_T, k.name, hot || k.locked ? C_HI : C_GRAY);
            cv_text(x - text_w(font, k.value) / 2, y0 + 14, font, k.value,
                    k.locked ? C_HI : k.inherit && IS_MIXER_PAGE(active_page) ? C_GRAY : C_WHITE);
            cv_rect(x - 24, y0 + 34, 48, 2, C_DIM);
            const int32_t at = clamp(ui.dial_q8[i], 0, 25600) * 48 / 25600;
            if (k.centred && IS_BUS_PAGE(active_page)) {   /* (1.4) EQ's bands from 0 DB */
                cv_rect(x + (at < 24 ? at - 24 : 0), y0 + 34, at < 24 ? 24 - at : at - 24, 2, hot ? C_HI : C_GRAY);
                cv_rect(x, y0 + 33, 1, 4, C_GRAY);
            } else
                cv_rect(x - 24, y0 + 34, at, 2, hot ? C_HI : C_GRAY);
            continue;
        }
        dial_face(x, y, 10 + knob_grow(i, 2), &k, i, hot, 2, 4);
        cv_text(x + 17, y0 + 2, &FONT_T, k.name, hot || k.locked ? C_HI : C_GRAY);
        if (k.locked)                        /* locked: a mark after its name */
            cv_rect(x + 17 + text_w(&FONT_T, k.name) + 3, y0 + 6, 3, 3, C_HI);
        const felucca_font_t *font = text_w(&FONT_S, k.value) <= 46 ? &FONT_S :
                                     text_w(&FONT_XS, k.value) <= 54 ? &FONT_XS : &FONT_T;   /* (CLEAN TAPE) */
        cv_text(x + 17, y0 + (font == &FONT_T ? 18 : 16), font, k.value, k.locked ? C_HI : k.inherit ? C_GRAY : C_WHITE);
    }
}

static void draw_knobs(void)
{
    int32_t h, r;
    if (IS_SOUND_PAGE(active_page))          /* the engine's icon, alive (the page and its number of how many there
                                              * until 0.49: the tabs now) */
        live_area(194, 22, 38, 20);
    draw_track_line(24);                     /* (0.50: the page's name here until 0.49) */
    if ((active_page == PAGE_MOD || IS_ENV_PAGE(active_page)) && SYNTH_IS_DRUM(track_sel)) {
        const char *m = active_page == PAGE_MOD ? "THE LFO IS S1-S4'S" : "A DRUM ENVELOPES ITSELF";
        cv_text(120 - text_w(&FONT_XS, m) / 2, 80, &FONT_XS, m, C_DIM);
        return;
    }
    if (curve_page()) draw_curve(43);
    draw_dials(knob_row(&h, &r), 15u, 0);
}

/* Fade background animation from 30 to 78 ms over the busy range.
 * Value tiles have their own budget, independent of the scene. */
static uint32_t frame_ms(void)
{
    const uint32_t load = plat_cpu_pct();
    /* Reserve time for input while a knob is moving. */
    if (load >= 65u && plat_ms() - ui.idle_at < 160u) return 78u;
    return load <= 55u ? 30u : load >= 95u ? 78u : 30u + (load - 55u) * 6u / 5u;
}

/* a list over the page (the tracks, the patterns, the preset slots, the presets' browser): what is under it stays */
static int list_open(void)
{
    return page_covered() || ui.patterns_until || ui.home_shown || ui.preset_shown || pb.open ||
           (ui.hint && ui.hint != HINT_STEP);
}

static int animate_dials(uint32_t now)
{
    if (!(IS_SOUND_PAGE(active_page) || active_page == PAGE_MOD || IS_ENV_PAGE(active_page) || IS_FX_PAGE(active_page) ||
          IS_ARP_PAGE(active_page) || IS_HOME_PAGE(active_page) ||
          active_page == PAGE_GLO || active_page == PAGE_MIDI || active_page == PAGE_USB ||
          active_page == PAGE_SCREEN || active_page == PAGE_DEMOS || active_page == PAGE_BLE || active_page == PAGE_LINK ||
          active_page == PAGE_BT_AUDIO || IS_MIXER_PAGE(active_page)) ||
        ui.splash_until || list_open()) return 0;
    if ((active_page == PAGE_MOD || IS_ENV_PAGE(active_page)) && SYNTH_IS_DRUM(track_sel))
        return 0;                            /* (0.58: a drum track's, no knobs: their tiles would wipe its line) */
    const uint32_t dt = now - ui.dial_at;
    if (dt < 30u && !ui.urgent) return 0;
    const uint32_t count = dial_count(), width = count == 4 ? 60 : 80;
    ui.urgent &= (uint8_t)((1u << count) - 1u);
    ui.dial_dirty |= ui.urgent;
    uint32_t hot = 0;
    for (uint32_t i = 0; i < count; i++) {
        hot |= (knob_since(i) < 450u) << i;
        if (knob_since(i) < 470u)
            ui.dial_dirty |= (uint8_t)(1u << i);   /* (growing, or settling back) */
    }
    ui.dial_dirty |= (uint8_t)(hot ^ ui.dial_hot);
    for (uint32_t i = 0; i < count; i++) {
        const int32_t target = dial_target(i), delta = target - ui.dial_q8[i];
        if (delta > 12 || delta < -12) {
            ui.dial_q8[i] += delta * (int32_t)(dt < 60u ? dt : 60u) / 80;
            ui.dial_dirty |= (uint8_t)(1u << i);
        } else ui.dial_q8[i] = target;
    }
    ui.dial_at = now;
    if (active_page == PAGE_USB || active_page == PAGE_DEMOS || active_page == PAGE_BLE || active_page == PAGE_LINK ||
        active_page == PAGE_BT_AUDIO)        /* (0.45: none) */
        ui.dial_dirty = 0;
    if (!ui.dial_dirty) return 0;
    /* One tile per frame even when a preset changes all values at once. */
    uint32_t dial = ui.urgent ? (uint32_t)__builtin_ctz(ui.urgent) : ui.dial_next % count;
    for (uint32_t n = 0; n < count; n++, dial = (dial + 1u) % count)
        if (ui.dial_dirty & 1u << dial) break;
    ui.dial_next = (uint8_t)((dial + 1u) % count);
    if (active_page == PAGE_HOME && !ui.step_mode)   /* (HOME's terricons: no knobs drawn) */
        return 0;
    if (active_page == PAGE_HOME || active_page == PAGE_SONG || IS_MIXER_PAGE(active_page) || IS_FX_PAGE(active_page) || IS_ARP_PAGE(active_page)) {   /* (small: SEQ's at the
                                                                   * page's top, 0.28; the mixer's and, 0.33, the
                                                                   * effect's in the bottom band) */
        cv_begin(width, CHIP_H, C_BLACK);
        draw_chips(0, 1u << dial, (int32_t)dial * width);
        cv_blit(dial * width, active_page == PAGE_HOME ? 36u : 180u + CHIP_Y);
    } else {
        int32_t h, r;
        const int32_t top = knob_row(&h, &r);
        cv_begin(width, (uint32_t)h, C_BLACK);
        draw_dials(0, 1u << dial, (int32_t)dial * width);
        cv_blit(dial * width, 36u + (uint32_t)top);
    }
    ui.urgent &= (uint8_t)~(1u << dial);
    ui.dial_frames++;
    return 1;
}

/* SEQ's page (HOME), in two views:
 *   HOME (the page as it opens): the song at a glance, a ridge of eight terricons (0.28; 0.27: concentric rings), a
 *   track each, S1 at the left and D4 at the right, each in a colour of its own, moving with its sound
 *   (draw_terricons). The bottom band names the track, its sound and engine.
 *   SEQ (step mode: the white keys the steps, the black ones the tracks): every track's 16 steps of the page shown,
 *   a row each, S1..S4 then D1..D4, named at the left; a step on lit (the selected track's in the theme's colour,
 *   brighter the harder), each track's own length and step playing, a note flashing white as it begins; under them
 *   the pattern's four pages, the one shown lit, the place playing travelling across them.
 * TEMPO, SWING and LENGTH are K1..K3 on both. While anything moves, the page redraws alone, ~30 times a second (10
 * while the sound is busy); still, nothing does. */
#define STRIP_Y 22                           /* the mixer's strip, redrawn as it plays: from here to the page's end */
#define SEQ_STRIP_Y 40                       /* SEQ's: under its knobs (at the page's top, CHIP_H high) */
#define GRID_Y 42                            /* SEQ: the tracks' rows, 15 apart (the drums' 4 lower), to 164: on into
                                              * the page's foot (0.30.1: two canvases, as HOME; the band one line) */
#define GRID_DY 15
#define CELL_H 13
#define GRID_DRUMS 4
#define POS_Y 167                            /* the pages */

static int32_t step_x(uint32_t i) { return 24 + (int32_t)i * 13 + (int32_t)(i / 4u) * 2; }   /* 12 wide (16: to 237) */

static uint16_t mix565(uint16_t a, uint16_t b, int32_t t)   /* a to b, t 0..256 */
{
    const int32_t ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ar + (br - ar) * t / 256) << 11) | ((ag + (bg - ag) * t / 256) << 5) | (ab + (bb - ab) * t / 256));
}

static int32_t flash256(uint32_t since, uint32_t ms)   /* a flash's strength: 256 as it begins, 0 ms later */
{
    return since < ms ? 256 - (int32_t)(since * 256u / ms) : 0;
}

static int32_t step_frac(uint32_t now)       /* how far through the step playing, 0..256 */
{
    /* (0.63: the selected track's own step, SPEED's: a 16th before, so a slower track's place stood still for the
     * rest of each step) */
    const uint32_t bpm = seq_bpm(&seq), ms = 15000u * seq_track_div(&seq.pat, track_sel) / (bpm ? bpm : 120u);
    return clamp((int32_t)((now - ui.step_at) * 256u / ms), 0, 256);
}

/* the pattern's four pages under either view: the one shown lit; where the selected track plays, travelling */
static void draw_pages(int32_t dy, uint32_t page, int32_t playing, int32_t frac)
{
    for (uint32_t p = 0; p < SEQ_PAGES; p++) {
        const int32_t x = step_x(p * 4u), w = step_x(p * 4u + 3u) + 12 - x;
        cv_rect(x, POS_Y + dy, w, 3, p * SEQ_PAGE >= TRK.length ? RGB(24, 24, 30) : p == page ? C_HI : C_DIM);
    }
    if (playing >= 0) {
        const int32_t x = step_x(0) + (playing * 256 + frac) * (step_x(15) + 12 - step_x(0)) / (int32_t)(SEQ_STEPS * 256u);
        cv_rect(x - 1, POS_Y + dy - 2, 3, 7, C_WHITE);
    }
}
