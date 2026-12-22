/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The knobs: SELECT, LFO's DEST, a page's knob, ALGO (and back), every encoder turned; input(), a frame's keys,
 * buttons and knobs read.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* SELECT: EDIT held, the sound's pages (round; 0.46, HOME held before); step recording, the step; else the track, on
 * every page */
static void select_turn(int32_t e)
{
    if (ui.preset_down) {                    /* SAVE held: the name the sound will take, a place's */
        const int32_t n = (int32_t)preset_places();
        ui.place = (uint8_t)(((int32_t)ui.place + e % n + n) % n);
        ui.preset_used = ui.preset_shown = 1;   /* (the slots shown at once; let go, nothing saved) */
        ui.redraw = 1;
    } else if (ui.edit_down) {
        const int32_t n = (int32_t)sound_pages();
        ui.edit_used = 1;
        ui.patterns_until = ui.tracks_until = ui.splash_until = 0;
        sound_activate((uint32_t)(((int32_t)ui.sound_page[track_sel] + e % n + n) % n));
        page_said();
    } else if (ui.page_down) {               /* GLO, FX or ARP held: its pages, round, as EDIT's */
        uint32_t n;
        const uint8_t *l = tab_list(active_page, &n);
        uint32_t at;
        tab_count(active_page, &at);
        ui.page_moved = 1;
        ui.patterns_until = ui.tracks_until = ui.splash_until = 0;
        if (l && n > 1u && page_button(active_page) == ui.page_down - 1u) {
            active_page = l[((int32_t)at + e % (int32_t)n + (int32_t)n) % (int32_t)n];
            if (IS_FX_PAGE(active_page)) fx_page = (uint8_t)active_page;
            else if (IS_ARP_PAGE(active_page)) arp_page = (uint8_t)active_page;
            else if (IS_ENV_PAGE(active_page)) env_page = (uint8_t)active_page;
            else glo_page = (uint8_t)active_page;
            page_said();
        }
    } else if (active_page == PAGE_SONG) {   /* (1.5) */
        song_select(e);
    } else if (ui.rec && !seq.playing) {
        const int32_t n = (int32_t)TRK.length;
        char t[8];
        ui.rec_pos = (uint8_t)(((int32_t)ui.rec_pos + e % n + n) % n);
        ui.view_page = (uint8_t)(ui.rec_pos / SEQ_PAGE);
        int_text(ui.rec_pos + 1, t);
        app_say("REC STEP", t);
    } else {
        pb_close();                          /* (0.27: another track: the browser closes) */
        track_select((uint32_t)clamp((int32_t)track_sel + e, 0, SYNTH_TRACKS - 1));
    }
}

/* LFO's K3: where the LFO goes (TIMBRE, MORPH, PITCH; 0.52: CUTOFF, the filter's) */
static void lfo_dest_turn(int32_t e)
{
    if (SYNTH_IS_DRUM(track_sel)) {
        app_say("LFO", "S1-S4 ONLY");
        return;
    }
    volatile int32_t *dest = &trk_mod[track_sel][2];
    const uint32_t destination = (uint32_t)clamp((int32_t)lfo_destination(*dest) + e, 0, (int32_t)LFO_DEST_CUTOFF);
    const int32_t value = destination == LFO_DEST_CUTOFF ? 101 : (int32_t)destination * 34;
    if (value != *dest) {
        *dest = value;
        set_dirty = 1;
        ui.preset_edited |= (uint8_t)(1u << track_sel);   /* (0.37: the sound's) */
    }
    app_say("LFO DEST", LFO_DEST_NAME[destination]);
}

/* the selected track's 6-op FM sound back to its engine's own (AUTO) values: a new engine, or ALGORITHM turned */
static void controls_auto(uint32_t t)
{
    const uint32_t f = plat_lock();
    set.controls[t].flags &= ~GRAV_CUSTOM_FM;
    memset(set.controls[t].value, GRAV_AUTO, GRAV_CONTROL_BYTES);
    plat_unlock(f);
}

/* a page's knob, 0..100: OSC, SHAPE, LFO, ENV, the effect's (the sound's edits marked *, 0.27) */
static void page_knob_turn(uint32_t page, uint32_t index, int32_t e)
{
    if ((page == PAGE_MOD || IS_ENV_PAGE(page)) && SYNTH_IS_DRUM(track_sel)) {
        app_say(page == PAGE_MOD ? "LFO" : "ENV", "S1-S4 ONLY");
        return;
    }
    volatile int32_t *value = param_of(page, index);
    const int32_t previous = *value;
    char t[12];
    if (value == &no_param)                  /* (0.52: FLT MOD's K3) */
        return;
    if (page == PAGE_FILTER && index == 2u) {   /* (0.72) TYPE: LP, BP, HP, then the models, each kept as an LP and
                                              * its MODEL */
        const int32_t was = param_value(page, index), now = clamp(was + e, 0, (int32_t)FLT_KNOB_TYPES - 1);
        if (now != was) {
            flt_knob_set(track_sel, now);
            set_dirty = 1;
            ui.preset_edited |= (uint8_t)(1u << track_sel);
        }
        param_text(page, index, now, t);
        app_say(param_name(page, index), t);
        return;
    }
    *value = page == PAGE_FX_ECHO && index == 1u ? clamp(previous + e, 0, GRAV_ECHO_TIMES - 1)
           : page == PAGE_ENV_2 && index == 1u ? clamp(previous + e, 0, (int32_t)PRESET_CURVES - 1)   /* CURVE */
           : page == PAGE_ENV_2 && index == 2u ? clamp(previous + e, 0, (int32_t)PRESET_RANGES - 1)   /* RANGE */
           : page == PAGE_CHARACTER && index == 1u ? clamp(previous + e, 0, (int32_t)PRESET_CHR_TYPES - 1)   /* (0.71)
                                                                                                    * TYPE */
           : page == PAGE_SUB && index == 1u ? clamp(previous + e, 0, (int32_t)PRESET_SUB_WAVES - 1)   /* WAVE */
           : page == PAGE_SUB && index == 2u ? clamp(previous + e, 0, (int32_t)PRESET_SUB_OCTS - 1)   /* OCTAVE */
           : page == PAGE_UNISON && index == 0u ? clamp(previous + e, 0, (int32_t)PRESET_UNISONS - 1)   /* (0.72)
                                                                                                    * UNISON */
           : page == PAGE_FLT_MOD && index == 2u ? clamp(previous / 2 * 2 + 2 * e, 0, (int32_t)PRESET_VEL_MAX)
                                                                                     /* (0.62) VEL, 2 a detent: a
                                                                                      * sound keeps it halved */
                                                        : clamp_percent(previous + e);
    if (*value != previous) {
        set_dirty = 1;
        if (page == PAGE_OSC || page == PAGE_SHAPE || page == PAGE_MOD ||
            IS_ENV_PAGE(page) || page == PAGE_FILTER || page == PAGE_FLT_MOD || page == PAGE_CHARACTER ||
            page == PAGE_SUB || page == PAGE_UNISON)   /* (0.37: the LFO and the envelope the sound's too; 0.52: the
                                              * filter; 0.71 CHARACTER, SUB; 0.72 UNISON) */
            ui.preset_edited |= (uint8_t)(1u << track_sel);
        if (page == PAGE_OSC && index == 2 && grav_controls_fm(*track_engine(track_sel)))
            controls_auto(track_sel);
        if (page == PAGE_UNISON && index == 0u && !previous && !trk_chr[track_sel][PRESET_CHR_DETUNE])
            trk_chr[track_sel][PRESET_CHR_DETUNE] = UNISON_DETUNE;   /* (0.72) on, with none: some (the voices
                                              * alike, a fixed comb: half as loud as one at worst) */
    }
    param_text(page, index, *value, t);
    if (page == PAGE_UNISON && index == 0u && *value + 1 > (int32_t)set.trk_voices[track_sel]) {
        char w[24];                          /* (0.72) more than the track's VOICES: as many as it has */
        w[0] = 0;
        text_cat(w, t);
        text_cat(w, ", VOICES ");
        text_cat(w, voices_text(set.trk_voices[track_sel]));
        app_say("UNISON", w);
        return;
    }
    app_say(page == PAGE_FX_HALL && active_page != page ? "HALL" :
            page == PAGE_SUB && active_page != page && !index ? "SUB" : param_name(page, index), t);
}

/* ALGO: the engines a track left, their extra controls (and the preset they were), two a track, the latest
 * first (algo_kept, above); ALGO back on one brings them back. An engine left as it comes (its controls AUTO, no
 * preset) is not kept, so turning through engines on the way forgets nothing */

static void algo_forget(uint32_t t, uint32_t engine)
{
    for (uint32_t i = 0; i < ALGO_KEPT; i++)
        if (algo_kept[t][i].used && algo_kept[t][i].engine == engine) {
            for (uint32_t j = i; j + 1u < ALGO_KEPT; j++)
                algo_kept[t][j] = algo_kept[t][j + 1u];
            algo_kept[t][ALGO_KEPT - 1u].used = 0;
            return;
        }
}

static uint32_t drum_index(uint32_t engine)
{
    return engine >= 24u ? engine - 24u + 3u : engine - 13u;
}

static void algo_keep(uint32_t t, uint32_t engine)
{
    const grav_controls_t *c = &set.controls[t];
    if (SYNTH_IS_DRUM(t)) {
        uint8_t *shape = drum_memory[t - SYNTH_S_TRACKS][drum_index(engine)];
        for (uint32_t i = 0; i < 3; i++) shape[i] = (uint8_t)drum_shape[t - SYNTH_S_TRACKS][i];
        shape[3] = 1;
    }
    int edited = (c->flags & GRAV_CUSTOM_FM) || preset_id[t] != PRESET_CUSTOM;
    for (uint32_t i = 0; i < GRAV_CONTROL_BYTES && !edited; i++)
        edited = c->value[i] != GRAV_AUTO;
    algo_forget(t, engine);
    if (!edited)
        return;
    for (uint32_t j = ALGO_KEPT - 1u; j > 0; j--)
        algo_kept[t][j] = algo_kept[t][j - 1u];
    algo_kept_t *k = &algo_kept[t][0];
    k->used = 1;
    k->engine = (uint8_t)engine;
    k->flags = (uint8_t)(c->flags & GRAV_CUSTOM_FM);
    k->preset = preset_id[t];
    k->edited = (uint8_t)(ui.preset_edited >> t & 1u);
    memcpy(k->value, c->value, GRAV_CONTROL_BYTES);
}

/* track t's engine now `engine`, its controls as it was left (1) or its own (AUTO). (0.63) The two as one for the
 * render: the engine was written first, and a block rendered between had the new engine with the old one's controls,
 * each byte meant for another knob (out of an engine's range: CHIPTUNE's arpeggiator with no notes, its loop without
 * an end in the audio interrupt) */
static int algo_back(uint32_t t, uint32_t engine)
{
    const algo_kept_t *k = 0;
    for (uint32_t i = 0; i < ALGO_KEPT && !k; i++)
        if (algo_kept[t][i].used && algo_kept[t][i].engine == engine)
            k = &algo_kept[t][i];
    const uint32_t f = plat_lock();
    *track_engine(t) = (uint8_t)engine;
    if (SYNTH_IS_DRUM(t)) {
        /* A kick's DRIVE shares the byte used for snare and hat LEVEL. */
        static const uint8_t initial[2][3] = {{75,75,0}, {75,0,100}};
        const uint8_t *shape = drum_memory[t - SYNTH_S_TRACKS][drum_index(engine)];
        if (!shape[3]) shape = initial[engine != GRAV_ENGINE_BASS_DRUM && engine != GRAV_ENGINE_SYN_KICK];
        for (uint32_t i = 0; i < 3; i++) drum_shape[t - SYNTH_S_TRACKS][i] = shape[i];
    }
    if (k) {
        set.controls[t].flags = (uint8_t)((set.controls[t].flags & ~GRAV_CUSTOM_FM) | k->flags);
        memcpy(set.controls[t].value, k->value, GRAV_CONTROL_BYTES);
    } else
        controls_auto(t);
    plat_unlock(f);
    if (!k)
        return 0;
    preset_t p;
    preset_capture(t, &p);
    const int id = preset_match(&user_presets, &p);
    const int edited = id == PRESET_CUSTOM && k->preset != PRESET_CUSTOM;   /* (a knob turned since: its *) */
    preset_id[t] = (int8_t)(id != PRESET_CUSTOM ? id : k->preset);
    if (edited || (id == PRESET_CUSTOM && k->edited))
        ui.preset_edited |= (uint8_t)(1u << t);
    else
        ui.preset_edited &= (uint8_t)~(1u << t);
    algo_forget(t, engine);
    return 1;
}

/* ALGO: the selected track's engine, in Plaits' order (a drum track: its six drums); its sound the engine's own (0.49:
 * or as it was left, algo_back), its first page, its splash a moment. The presets' browser closes */
static void algo_turn(int32_t e)
{
    pb_close();
    uint8_t *engine = track_engine(track_sel);
    algo_keep(track_sel, *engine);
    set_dirty = 1;
    if (!algo_back(track_sel, SYNTH_IS_DRUM(track_sel) ? grav_drum_step(*engine, e) : grav_engine_step(*engine, e))) {
        preset_id[track_sel] = PRESET_CUSTOM;
        ui.preset_edited &= (uint8_t)~(1u << track_sel);
    }
    ui.sound_page[track_sel] = 0;
    if (IS_SOUND_PAGE(active_page))
        sound_activate(0);
    ui.splash_until = plat_ms() + 1500u;
    app_say("ALGO", grav_engine_name(*engine));
}

/* (0.70) GLO's pages, none with a fourth knob: K4 walks their tabs, GLO to DEBUG (no round: an end is an end) */
static int glo_tab_turn(int32_t e)
{
    uint32_t n, at;
    const uint8_t *l = tab_list(active_page, &n);
    if (l != TABS_GLO)
        return 0;
    tab_count(active_page, &at);
    const uint8_t to = l[clamp((int32_t)at + e, 0, (int32_t)n - 1)];
    if (to != active_page) {
        active_page = glo_page = to;
        ui.patterns_until = ui.tracks_until = ui.splash_until = 0;
        page_said();
        ui.redraw = 1;
    }
    return 1;
}

/* HOME + K4 is the only pattern shortcut on the encoders. */
static void fourth_turn(int32_t e)
{
    uint32_t page, slot;
    if (ui.home_down) {
        ui.home_used = 1;
        ui.confirm = 0;
        pattern_pick((int32_t)(seq.next != SEQ_NO_PATTERN ? seq.next : seq.pattern) + e);
    } else if (ui.edit_down && grav_controls_fm(*track_engine(track_sel))) {
        ui.edit_used = 1;
        ui.fm_deep[track_sel] = e > 0;
        sound_page_fit(track_sel);
        app_say("FM", e > 0 ? "DEEP" : "QUICK");
    } else if (active_page == PAGE_TEMPO || active_page == PAGE_HOME) {   /* (0.70: the terricons' HOME too, whose
                                                                         * K1..K3 are TEMPO's) */
        speed_turn(e);
    } else if (op_selector()) {
        ui.fm_op[track_sel] = (uint8_t)clamp(ui.fm_op[track_sel] + e, 0, 5);
        page_said();
    } else if (IS_SC_PAGE(active_page)) {
        sidechain_turn(3, e);
    } else if (IS_BUS_KNOB(active_page, 3u)) {
        bus_turn(3, e);
    } else if (active_page == PAGE_SOUND) {
        sound_param_turn(active_page, 3, e);
    } else if (active_page == PAGE_RANDOM) {
        random_turn(3, e);
    } else if (active_page == PAGE_PATTERN) {
        part_turn(PART_TEMPO, e);
    } else if (active_page == PAGE_SONG) {
        song_turn(3, e);
    } else if (glo_tab_turn(e)) {
    } else if (fourth_target(active_page, &page, &slot)) {
        if (page == PAGE_OUTPUT || page == PAGE_CLICK) sound_param_turn(page, slot, e);
        else if (page == PAGE_PAN) pan_turn(slot, e);
        else if (page == PAGE_MIXER) mixer_turn(slot, e);
        else if (IS_ARP_PAGE(page)) arp_turn(page, slot, e);
        else if (page == PAGE_GLO) voices_turn(e);   /* (0.72: UNISON's K4) */
        else if (!SYNTH_IS_DRUM(track_sel) || IS_FX_PAGE(page)) page_knob_turn(page, slot, e);
    }
}

static void encoder_turn(uint32_t k, int32_t e)
{
    const int knob = k >= EN_K1 && k <= EN_K3;
    const uint32_t index = k - EN_K1;
    const uint8_t redraw_before = ui.redraw;
    ui.home_used |= ui.home_down;             /* (1.7) a knob turned while HOME, SEQ or EDIT is held: no taps when let go */
    ui.seq_used |= ui.seq_down;
    ui.edit_used |= ui.edit_down;
    pown_now();                               /* (1.3: a knob turns what it shows: the pattern's, if tails kept it back) */
    ui.turns[k] += e;
    ui.turned_at[k] = plat_ms();
    if (k >= EN_K1 && active_page != PAGE_DEBUG && !ui.turn_pending) {
        ui.turn_at = ui.turned_at[k];
        ui.turn_pending = 1;
    }
    ui.redraw = 1;
    if (IS_PERF(active_page) && k >= EN_K1 && k <= EN_K4 && !ui.home_down && !ui.preset_down) {
        perf_turn(index, e);
        return;
    }
    uint32_t page, slot;
    knob_address(index, &page, &slot);
    const int param = knob || k == EN_K4;
    const int lock = param ? lock_param(page, slot) : -1;
    const int held = ui.step_held >= 0 || (ui.step_mode && ui.lock_held);
    if (param && ui.lock_held)                /* a step held and a knob turned, locked or not: let go, not a
                                              * tap */
        ui.lock_touched |= ui.lock_held;
    if (k == EN_K4 && ui.home_down)
        fourth_turn(e);
    else if (held && (k == EN_ALGO || (param && ui.edit_down))) {   /* (1.2: with EDIT, all four the step's own) */
        if (param) ui.edit_used = 1;
        if (k == EN_K1 || k == EN_K2)
            step_time_turn(k == EN_K2, e);
        else
            step_lock_turn(k == EN_K4 ? SEQ_LK_SLIDE : SEQ_LK_COND, e);
    } else if (k == EN_K4 && ui.edit_down && grav_controls_fm(*track_engine(track_sel)))
        fourth_turn(e);
    else if (k == EN_K4 && ui.edit_down) {   /* (0.70) EDIT + K4, no step held, no 6-OP views: SLIDE's gesture
                                              * begun the wrong way round. Nothing changed (it turned the page's
                                              * fourth knob before), and EDIT let go is no tap (the next page) */
        ui.edit_used = 1;
        app_say("SLIDE", "HOLD A STEP FIRST");
    }
    else if (knob && ui.step_held >= 0 && active_page == PAGE_HOME)   /* (the grid's) */
        step_turn(index, e);
    else if (param && ((ui.step_mode && ui.lock_held) || (ui.rec && seq.playing && ui.rec_down)) &&
             lock >= 0)   /* a lock: on the steps held, or, REC held recording live
                                                     * (0.53; every knob until 0.52), the one playing */
        lock_turn(page, (uint32_t)lock, slot, e);
    else if (param && held)
        app_say("LOCK", "NOT ON THIS PAGE");
    else if (param && ui.seq_down && !ui.lock_held && ui.step_held < 0 && active_page != PAGE_HOME &&
             active_page != PAGE_TEMPO && lock >= 0)   /* (0.62) SEQ held: a lock on every
                                                                                 * step, the pattern's */
        lock_turn(page, (uint32_t)lock, slot, e);
    else if (knob && active_page == PAGE_DEBUG)   /* (K4: GLO's tabs, fourth_turn) */
        debug_turn(index, e);
    else if (knob && (active_page == PAGE_HOME || active_page == PAGE_TEMPO))
        seq_turn(index, e);
    else if (k == EN_SELECT)
        select_turn(e);
    else if (knob && IS_SC_PAGE(active_page))
        sidechain_turn(index, e);
    else if (knob && IS_BUS_PAGE(active_page))
        bus_turn(index, e);
    else if (knob && active_page == PAGE_MIXER)
        mixer_turn(index, e);
    else if (knob && active_page == PAGE_PAN)
        pan_turn(index, e);
    else if (knob && active_page == PAGE_MIX_FLT)
        mix_flt_turn(index, e);
    else if (knob && active_page == PAGE_SCREEN) {
        if (index == 0u)                     /* (K1 THEME, K2 SKY, K3 SHOW since 0.44) */
            theme_turn(e);
        else if (index == 1u)
            sky_turn(e);
        else
            show_turn(e);
    } else if (knob && active_page == PAGE_GLO)
        glo_turn(index, e);
    else if (knob && active_page == PAGE_MIDI)
        midi_turn(index, e);
    else if (knob && active_page == PAGE_USB)
        ;                                    /* (the ten channels shown: no knob) */
    else if (knob && active_page == PAGE_BLE) {
        if (index == 0u)                     /* (K1 alone) */
            bt_turn(e);
    }
    else if (knob && active_page == PAGE_LINK)
        link_turn(index, e);
    else if (knob && active_page == PAGE_DEMOS)
        demos_turn(index, e);
    else if (k == EN_K1 && active_page == PAGE_FX_TAPE)
        quality_turn(e);
    else if (knob && active_page == PAGE_RANDOM)
        random_turn(index, e);
    else if (knob && active_page == PAGE_PATTERN)
        part_turn(index, e);
    else if (knob && active_page == PAGE_SONG)
        song_turn(index, e);
    else if (knob && IS_ARP_PAGE(active_page))
        arp_turn(active_page, index, e);
    else if (k == EN_K3 && active_page == PAGE_MOD)
        lfo_dest_turn(e);
    else if (knob && (active_page == PAGE_SOUND || active_page == PAGE_OUTPUT || active_page == PAGE_CLICK))
        sound_param_turn(active_page, index, e);
    else if (knob)
        page_knob_turn(active_page, index, e);
    else if (k == EN_K4)
        fourth_turn(e);
    else if (k == EN_PRESET)
        preset_turn(e);
    else if (k == EN_ALGO)
        algo_turn(e);

    /* Sound, filter and envelope controls have independent tiles. A
     * changed routing, patch or operator can relabel the whole row. */
    if (param && !ui.step_mode && !ui.btn && !ui.splash_until && !ui.tracks_until &&
        !ui.patterns_until && !pb.open && !ui.show && !ui.logo && !ui.hint &&
        (active_page == PAGE_FILTER || active_page == PAGE_FLT_MOD || active_page == PAGE_CHARACTER ||
         active_page == PAGE_SUB ||
         (active_page == PAGE_OSC && !grav_controls_fm(*track_engine(track_sel))) ||
         (active_page == PAGE_ENV && !SYNTH_IS_DRUM(track_sel)))) {
        ui.redraw = redraw_before;
        ui.redraw_band = 1;
        ui.urgent |= (uint8_t)(1u << index);
        if (active_page == PAGE_FILTER || active_page == PAGE_FLT_MOD || IS_ENV_PAGE(active_page))
            ui.curve_dirty = 1;
    }
    /* A manual mixer/FX turn changes the bottom controls. The scene or
     * meter strip refreshes independently. Never discard a pending redraw. */
    if ((knob || (k == EN_K4 && !ui.home_down && !ui.edit_down)) && (IS_MIXER_PAGE(active_page) || IS_FX_PAGE(active_page)) &&
        !ui.step_mode && !ui.btn && !ui.splash_until && !ui.tracks_until &&
        !ui.patterns_until && !pb.open && !ui.show && !ui.logo) {
        ui.redraw = redraw_before;
        ui.redraw_band = 1;
        ui.redraw_grid = 1;
    }
}

#ifdef PLAT_HOST
static uint32_t input_late;                  /* (the tests' late N: the device's clock runs on through a frame, its input
                                              * read some ms after the frame's now; the host's stands still in one) */
#define INPUT_MS() (plat_ms() + input_late)
#else
#define INPUT_MS() plat_ms()
#endif

static void input(void)
{
    const uint32_t tapped = plat_buttons_pressed();
    const uint32_t btn = plat_buttons() | (tapped & ~ui.btn);   /* (1.7: a button let go again within a long frame:
                                              * down now, up at the next look) */
    ui.drawing = 0;
    touch_poll();                            /* the sensed keys' presses, velocities and pressure */
    const uint32_t keys = touch_keys();
    if ((btn & 1u << B_SAVE) && !(ui.btn & 1u << B_SAVE)) {   /* (SAVE latched before the keys: a white key in the
                                                               * same frame is a slot) */
        ui.preset_down = 1;
        ui.preset_used = ui.preset_shown = ui.preset_saved = 0;
        ui.preset_at = plat_ms();
    }
    int touched = (btn & ~ui.btn) != 0;      /* a button or a knob: the show ends (a key: it plays on) */
    if (touched || (keys & ~ui.keys))
        ui.idle_at = INPUT_MS();
    keys_input(keys);
    for (uint32_t k = 0; k < NB; k++)
        if ((btn & 1u << k) && !(ui.btn & 1u << k)) {
            pown_now();
            button_press(k);
        }
    buttons_let_go(btn);
    fill_follow();
    for (uint32_t k = 0; k < NE; k++) {
        const int32_t e = plat_enc((int)k);
        if (e) {
            encoder_turn(k, e);
            touched = 1;
            ui.idle_at = INPUT_MS();
        }
    }
    if (touched && ui.show)
        show_end();
    if (btn != ui.btn || (keys != ui.keys && (ui.step_mode || ui.rec || ui.home_down || ui.preset_down)))
        ui.redraw = 1;                       /* (the keys are not drawn: a key redraws where it acts) */
    ui.keys = keys;
    ui.btn = btn;
    rec_midi();                              /* (MIDI in's notes, recording live) */
    midi_cc();                               /* (0.76) and its control changes */
    lights(btn, keys);                       /* (0.53: step mode stays on another page, its keys the steps; until 0.52
                                              * the white keys played again there, step mode SEQ's page alone) */
}

void app_input_only(void) { input(); }

/* (1.7) what cannot wait for the frame's end, between its strips (app_blit_gap): PLAY, and the keys as notes. Under a
 * heavy pattern a frame takes 100 to 300 ms: STOP and a key played came that late. The rest, and the keys with
 * another meaning (a button held, step mode, a page of its own keys), as before: once a frame */
static void input_urgent(void)
{
    if (!ui.drawing)
        return;
    ui.drawing = 0;                          /* (a page drawn from here: not again) */
    const uint32_t btn = plat_buttons(), play = 1u << B_PLAY;
    if ((btn & play) && !ui.btn) {
        ui.btn |= play;
        ui.idle_at = INPUT_MS();
        play_press();
        ui.redraw = 1;
    }
    if (!(ui.btn & ~play) && !ui.step_mode && !IS_PERF(active_page) && !IS_MIXER_PAGE(active_page) &&
        active_page != PAGE_SONG && active_page != PAGE_TEMPO && !keys_taken()) {
        touch_poll();
        const uint32_t keys = touch_keys();
        if (keys != ui.keys) {
            ui.idle_at = INPUT_MS();
            keys_input(keys);
            ui.keys = keys;
        }
    }
    ui.drawing = 1;
}
