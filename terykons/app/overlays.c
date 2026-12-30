/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Over a page: SEQ's and EDIT's hints, SAVE's slots, the presets' browser, the track's card (SELECT), CLEAR's, ALGO's splash; SEQ's
 * strip alone.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* SEQ's or EDIT's hint: its title, what letting go does ("": nothing), and its rows, a control and what it does
 * with the button held. SEQ: a white key the LENGTH, REC the track cleared (held: its sound too, 1.13), OCT-/+ the track copied and pasted
 * (0.77), K2 (where TEMPO, SWING, LENGTH are) every track's swing and K3 the track doubled or halved (0.77); EDIT: a
 * white key its step's locks cleared, SELECT the sound's pages, OCT-/+ the octave (1.9), and where the locks are; (1.2) a step held first, then
 * EDIT: the knobs' (HINT_STEP) */
#define HINT_ROWS 5u
static uint32_t hint_rows(const char **title, const char **go, const char *key[HINT_ROWS], const char *what[HINT_ROWS],
                          char *clear)
{
    uint32_t n = 0;
    if (ui.hint == HINT_SEQ) {
        *title = "SEQ HELD";
        *go = ui.rec ? "" : !ui.step_mode ? "STEP MODE" : active_page != PAGE_HOME ? "THE GRID" :
              ui.step_mode == 1 ? "THE TRACK" : "STEP MODE OFF";
        clear[0] = 0;
        text_cat(clear, "CLEAR ");
        text_cat(clear, TRACK_NAME[track_sel]);
        text_cat(clear, ", HOLD: SOUND");
        key[n] = "KEY", what[n++] = "LENGTH";
        key[n] = "REC", what[n++] = clear;
        key[n] = "OCT-/+", what[n++] = "COPY, PASTE TRACK";
        if (active_page == PAGE_HOME || active_page == PAGE_TEMPO) {
            key[n] = "K2", what[n++] = "SWING, ALL TRACKS";
            key[n] = "K3", what[n++] = "LENGTH X2, /2";
        }
    } else if (ui.hint == HINT_STEP) {
        *title = "STEP AND EDIT HELD";
        *go = "";
        key[n] = "K1", what[n++] = "MICRO";
        key[n] = "K2", what[n++] = "RATCHET";
        key[n] = "K3", what[n++] = "COND";
        key[n] = "K4", what[n++] = "SLIDE";
    } else {
        *title = "EDIT HELD";
        *go = "";
        key[n] = "KEY", what[n++] = "CLEAR ITS LOCKS";
        key[n] = "SELECT", what[n++] = "THE SOUND'S PAGES";
        key[n] = "OCT-/+", what[n++] = ui.step_mode ? "PAGE OF STEPS" : "OCTAVE";   /* (1.9) */
        if (grav_controls_fm(*track_engine(track_sel)))
            key[n] = "K4", what[n++] = "QUICK / DEEP";
        else
            key[n] = "LOCKS", what[n++] = ui.step_mode ? "HOLD A STEP, TURN" : "SEQ, HOLD A STEP";
        if (ui.step_mode)                    /* (1.2: the step first, EDIT after it: MICRO, RATCHET, COND, SLIDE) */
            key[n] = "STEP", what[n++] = "HELD FIRST: MICRO, RATCHET";
    }
    return n;
}

static void hint_say(void)                   /* (to a screen reader: SEQ HELD: KEY LENGTH, REC CLEAR S1 ...) */
{
    const char *title, *go, *key[HINT_ROWS], *what[HINT_ROWS];
    char clear[24], t[200];
    const uint32_t n = hint_rows(&title, &go, key, what, clear);
    t[0] = 0;
    text_cat(t, title);
    for (uint32_t i = 0; i < n; i++) {
        text_cat(t, i ? ", " : ": ");
        text_cat(t, key[i]);
        text_cat(t, " ");
        text_cat(t, what[i]);
    }
    if (*go) {
        text_cat(t, "; LET GO: ");
        text_cat(t, go);
    }
    if (ann_on())
        ann_say(t, 0, ANN_NOW);
}

static void draw_hint(void)                  /* (over the page's foot: the title, LET GO and what; the rows) */
{
    const char *title, *go, *key[HINT_ROWS], *what[HINT_ROWS];
    char clear[24];
    const uint32_t n = hint_rows(&title, &go, key, what, clear);
    int32_t h = 10 + 17 * ((int32_t)n + 1), y = 140 - h;
    if (y < 30) {                            /* (five rows: from under the tabs, as the other frames, so no line of the
                                              * page is cut at its top; the rows in the middle) */
        h += y - 20;
        y = 20;
    }
    const int32_t o = (h - 10 - 17 * ((int32_t)n + 1)) / 2;
    cv_rect(4, y, 232, h, C_LINE);
    cv_rect(5, y + 1, 230, h - 2, C_BLACK);
    cv_text(12, y + o + 5, &FONT_XS, title, C_HI);
    if (*go) {
        const int32_t wg = text_w(&FONT_XS, go);
        cv_text(228 - wg, y + o + 5, &FONT_XS, go, C_WHITE);
        cv_text(228 - wg - 6 - text_w(&FONT_XS, "LET GO"), y + o + 5, &FONT_XS, "LET GO", C_GRAY);
    }
    cv_rect(12, y + o + 22, 216, 1, C_LINE);
    for (uint32_t i = 0; i < n; i++) {
        cv_text(12, y + o + 27 + 17 * (int32_t)i, &FONT_XS, key[i], C_GRAY);
        cv_text(66, y + o + 27 + 17 * (int32_t)i, &FONT_XS, what[i], C_WHITE);
    }
}

static void draw_preset_slots(void)
{
    char t[12];
    cv_rect(4, 20, 232, 123, C_LINE);
    cv_rect(5, 21, 230, 121, C_BLACK);
    cv_text(12, 24, &FONT_XS, "SAVE AS", C_HI);   /* and the name, SELECT's */
    cv_text(12 + text_w(&FONT_XS, "SAVE AS") + 6, 22, &FONT_S, preset_place(ui.place), C_WHITE);
    int_text(ui.preset_page + 1, t);
    text_cat(t, "/4");
    cv_text(195, 24, &FONT_XS, t, C_WHITE);
    for (uint32_t n = 0; n < 16u; n++) {
        const uint32_t slot = 16u * ui.preset_page + n;
        const int used = preset_used(&user_presets, slot), held = ui.key_preset >> WHITE_KEYS[n] & 1u;
        const int32_t x = 9 + (int32_t)(n % 4u) * 57, y = 41 + (int32_t)(n / 4u) * 21;
        cv_rect(x, y, 53, 20, held ? C_HI : C_LINE);
        if (!held) cv_rect(x + 1, y + 1, 51, 18, C_BLACK);
        int_text(slot + 1, t);
        cv_text(x + 6, y + 2, &FONT_S, t, held ? C_BLACK : used ? C_WHITE : C_DIM);
        if (used) cv_text(x + 39, y + 5, &FONT_XS, preset_user(&user_presets, slot)->drum ? "D" : "S",
                          held ? C_BLACK : C_HI);
    }
    cv_text(10, 128, &FONT_T, "SELECT NAME  OCT-/+ PAGE  KEY SAVE", C_GRAY);
}

/* the presets' browser, over the page: PRESETS and what it shows (ALL ENGINES, or the engine's); five rows, the
 * one playing framed: its engine's icon, its name, its kind; at the foot what OCT+ and OCT- do */
static void draw_preset_browser(void)
{
    char t[40];
    int32_t shown = 0, at = 0, top;
    cv_rect(4, 20, 232, 122, C_LINE);
    cv_rect(5, 21, 230, 120, C_BLACK);
    if (pb.step) {                           /* a step's sound: STEP 3 (+ the others held) */
        uint8_t st[SEQ_PAGE];
        const uint32_t h = steps_held(st);
        t[0] = 0;
        if (h && st[0] == SEQ_STEP_ALL)      /* (0.63: SEQ held, the pattern's sound of the track; "STEP 256") */
            text_cat(t, "ALL STEPS");
        else {
            text_num(t, "STEP ", h ? st[0] + 1 : 0);
            if (h > 1u) {
                text_num(t, " +", (int32_t)h - 1);
            }
        }
        text_cat(t, " SOUND");
        cv_text(12, 24, &FONT_XS, t, C_HI);
    }
    t[0] = 0;
    if (pb.step)
        text_cat(t, pb.all || pb.list[pb.sel] == PB_OWN ? "ALL" : "ENGINE");
    else {
        text_cat(t, pb.all ? "ALL  " : "ONLY  ");
        text_cat(t, grav_engine_name(pb_engine(pb.sel)));
    }
    cv_text(228 - text_w(&FONT_T, t), 26, &FONT_T, t, C_GRAY);
    for (int32_t i = 0; i < pb.n; i++)       /* the one playing's place among those shown */
        if (pb_shown(i)) {
            if (i == pb.sel)
                at = shown;
            shown++;
        }
    if (!pb.step) {
        int_text(at+1, t);
        text_num(t, "/", shown);
        cv_text(12, 24, &FONT_XS, t, C_HI);
    }
    cv_rect(9, 38, 222, 1, C_LINE);
    cv_rect(9 + at * 214 / (shown > 1 ? shown-1 : 1), 37, 8, 2, C_HI);
    top = clamp(at - (int32_t)PB_ROWS / 2, 0, shown > (int32_t)PB_ROWS ? shown - (int32_t)PB_ROWS : 0);
    for (int32_t i = 0, k = 0; i < pb.n && k < top + (int32_t)PB_ROWS; i++) {
        if (!pb_shown(i))
            continue;
        if (k++ < top)
            continue;
        const int32_t y = 42 + (k - 1 - top) * 17, sel = i == pb.sel, own = pb.list[i] == PB_OWN;
        const uint32_t e = own ? *track_engine(pb.track) : pb_engine(i);
        const int id = pb_id(i);
        const char *name = own ? "OWN SOUND" : preset_title(&user_presets, e, SYNTH_IS_DRUM(pb.track), id);
        icon_t ic;
        if (sel) {
            cv_rect(8, y - 1, 224, 17, C_HI);
            cv_rect(11, y, 220, 15, mix565(C_BLACK, C_HI, 36));
        }
        memset(&ic, 0, sizeof ic);           /* its engine's icon, small and still */
        ic.x = 12; ic.y = y + 2; ic.w = 18; ic.h = 11; ic.small = 1;
        ic.k[0] = ic.k[1] = ic.k[2] = 0.5f;
        icon_draw(e, &ic);
        cv_text(36, y - 1, &FONT_S, name ? name : "", sel ? C_WHITE : C_GRAY);
        const char *cat = own ? preset_label(pb.track) :
            id >= PRESET_CLUB && SYNTH_IS_DRUM(pb.track) && (e == GRAV_ENGINE_HI_HAT || e == GRAV_ENGINE_RING_HAT) ?
            (id >= PRESET_OPEN ? "OPEN" : "CLOSED") : PRESET_CATEGORY[preset_category(e, id)];   /* (0.51: the
                                                                     * track's own: its preset) */
        cv_text(226 - text_w(&FONT_T, cat), y + 2, &FONT_T, cat, sel ? C_HI : C_DIM);
    }
    cv_text(12, 128, &FONT_T, pb.step ? "OCT+ ALL / ENGINE    OCT- CANCEL" :
            "EDIT+PRESET JUMP   OCT+ MODE   OCT- BACK", C_GRAY);
}

/* (1.13) FONT_L's text at (x, y) twice its size, the pixels between two of its own between their alphas, the edges sharp
 * again. Read from the face as it is stored (font_trim: a glyph's left, top and rows, then those rows, two a byte) */
static uint32_t big_alpha(const uint8_t *g, int32_t w, int32_t u, int32_t v)
{
    if (u < 0 || v < 0 || u >= w || v >= g[2])
        return 0;
    const uint32_t a = g[3 + v * ((w + 1) / 2) + u / 2];
    return u & 1 ? a & 15u : a >> 4;
}

static void big_text(int32_t x, int32_t y, const char *s, uint16_t c)
{
    for (; *s; s++) {
        const uint32_t i = glyph(&FONT_L, (uint8_t)*s);
        const uint8_t *const g = FONT_L.data + FONT_L.off[i];
        const int32_t w = FONT_L.bw[i], x0 = x + 2 * (g[0] - FONT_L.pad), y0 = y + 2 * g[1];
        for (int32_t j = -1; j <= 2 * g[2]; j++)
            for (int32_t k = -1; k <= 2 * w; k++) {
                const int32_t u = k >> 1, v = j >> 1, du = k & 1 ? 1 : -1, dv = j & 1 ? 1 : -1;
                const int32_t a = (int32_t)(9u * big_alpha(g, w, u, v) + 3u * big_alpha(g, w, u + du, v) +
                                            3u * big_alpha(g, w, u, v + dv) + big_alpha(g, w, u + du, v + dv));   /* 0..240 */
                const int32_t to = clamp(2 * a - 112, 0, 256);
                if (to)
                    cv_pset(x0 + k, y0 + j, mix565(cv_get(x0 + k, y0 + j), c, to));
            }
        x += 2 * FONT_L.adv[i];
    }
}

/* the track's steps, 16 a row, as many rows as its LENGTH takes (1..4), from y down 18 at most */
static void draw_card_steps(int32_t y)
{
    const int32_t rows = ((int32_t)TRK.length + 15) / 16, h = rows == 1 ? 12 : (20 - 2 * rows) / rows;
    for (int32_t i = 0; i < (int32_t)TRK.length; i++)
        cv_rect(8 + (i & 15) * 13 + (i >> 2 & 3) * 6, y + (i >> 4) * (h + 2), 11, h, TRK.step[i].on ? C_HI : C_LINE);
}

/* SELECT turned: the track for a moment, over the whole page (1.13; a table of the eight until 1.12): the eight in a row, the
 * selected one filled, a silent one dim, a mark under those with steps; its name large, its icon alive; its voices, the
 * share of the render they take as it plays (0.62) and why it is silent; its engine, its preset, its steps */
static void draw_tracks(void)
{
    const uint32_t tr = track_sel;
    const char *const e = grav_engine_name(*track_engine(tr));
    char t[8];
    for (uint32_t k = 0; k < SYNTH_TRACKS; k++) {
        const int32_t x = 6 + (int32_t)k * 28 + (k >= SYNTH_S_TRACKS ? 6 : 0);
        const int sel = k == tr;
        if (sel)
            cv_rect(x, 4, 26, 20, C_HI);
        cv_text(x + 13 - text_w(&FONT_S, TRACK_NAME[k]) / 2, 6, &FONT_S, TRACK_NAME[k],
                sel ? C_BLACK : seq.mute >> k & 1u ? C_DIM : C_GRAY);
        if (track_used(k))
            cv_rect(x + 9, 26, 8, 2, sel ? C_HI : C_GRAY);
    }
    cv_rect(6, 33, 228, 1, C_LINE);
    big_text(8, 34, TRACK_NAME[tr], C_HI);
    live_area(88, 40, 90, 50);
    const char *const state = track_state(tr);
    const int32_t load = ui.cpu ? (int32_t)(grav_track_load[tr] + 0.5f) : 0;
    t[0] = 0;
    if (load > 0) {
        int_text(load > 99 ? 99 : load, t);
        text_cat(t, "%");
    }
    char v[12];
    v[0] = 0;
    if (SYNTH_IS_DRUM(tr) || set.trk_voices[tr])
        text_cat(v, track_voices_text(tr));
    if (v[0] < 'A' && v[0])                  /* (a number) */
        text_cat(v, " VOICES");
    cv_text(232 - text_w(&FONT_XS, v), 40, &FONT_XS, v, C_GRAY);
    cv_text(232 - text_w(&FONT_XS, t), 56, &FONT_XS, t, load >= 25 ? C_RED : C_GRAY);
    cv_text(232 - text_w(&FONT_XS, state), 72, &FONT_XS, state, state[0] == 'S' ? C_HI : C_RED);
    const int wide = text_w(&FONT_M, e) > 140;   /* (a long engine's name: room for the preset's) */
    cv_text(8, wide ? 101 : 95, wide ? &FONT_B : &FONT_M, e, C_WHITE);
    if (preset_id[tr] != PRESET_CUSTOM) {
        const char *const p = preset_label(tr);
        const int32_t w = text_w(&FONT_XS, p);
        cv_text(232 - w, 102, &FONT_XS, p, C_GRAY);
    }
    draw_card_steps(125);
}

/* (1.13) SEQ or HOME held and REC pressed (clear.c): what is gone, ticked, and what goes with REC kept down, a bar filling
 * until then */
static void draw_clear(void)
{
    const int all = clr.what == CLR_PATTERN;
    const char *const what[3] = {"STEPS", "AUTOMATION", all ? "SOUNDS, MIXER" : "SOUND"};
    const char *const title = clr.sound ? "EMPTY" : "CLEAR";
    char t[8];
    cv_rect(6, 4, 228, 28, C_HI);
    t[0] = 0;
    if (all)
        text_num(t, clr.at_pattern < 9u ? "P0" : "P", (int32_t)clr.at_pattern + 1);
    else
        text_cat(t, TRACK_NAME[clr.track]);
    cv_text(12, 5, &FONT_M, t, C_BLACK);
    cv_text(228 - text_w(&FONT_M, title), 5, &FONT_M, title, C_BLACK);
    for (int32_t i = 0; i < 3; i++) {
        const int32_t y = 41 + i * 23;
        const int done = i < 2 || clr.sound;
        cv_rect(8, y, 16, 16, done ? C_HI : C_DIM);
        if (!done)
            cv_rect(10, y + 2, 12, 12, C_BLACK);
        for (int32_t k = 0; k < 3 && done; k++) {
            cv_line(11, y + 7 + k, 14, y + 10 + k, C_BLACK);
            cv_line(14, y + 10 + k, 20, y + 4 + k, C_BLACK);
        }
        cv_text(32, y, &FONT_B, what[i], done ? C_WHITE : C_GRAY);
        const char *const r = i == 2 ? (done ? "AS NEW" : "HOLD REC") : all ? "8 TRACKS" : "";
        cv_text(232 - text_w(&FONT_XS, r), y + 1, &FONT_XS, r, done ? C_GRAY : C_HI);
    }
    cv_rect(8, 110, 224, 6, C_LINE);
    cv_rect(8, 110, clr.sound ? 224 : 14 * (int32_t)clr.bar, 6, C_HI);
    cv_text(8, 124, &FONT_XS, "UNDO: HOME + SEQ", C_GRAY);
}

/* ALGO turned: the engine's splash for a moment, over the page: its icon, alive; its name; its line */
static void draw_splash(void)
{
    const uint32_t e = *track_engine(track_sel);
    const char *name = grav_engine_name(e);
    cv_rect(4, 20, 232, 118, C_LINE);
    cv_rect(5, 21, 230, 116, C_BLACK);
    live_area(50, 24, 140, 60);
    {                                        /* its place in ALGO's order: 3 / 24 */
        char t[12];
        const int drum = SYNTH_IS_DRUM(track_sel);
        int_text((int32_t)grav_engine_rank(drum, e) + 1, t);
        text_num(t, " / ", drum ? 6 : GRAV_ENGINE_COUNT);
        cv_text(228 - text_w(&FONT_XS, t), 24, &FONT_XS, t, C_GRAY);
    }
    {                                        /* (0.62) its cost, five bars: a guide to how heavy it is. (0.63: left
                                              * of the icon's live area, x 50 on. The last two stood in it, to x 56:
                                              * the icon's next frame wiped them, a heavy engine's 4 and 5 gone) */
        const uint32_t c = grav_engine_cost(e);
        cv_text(10, 24, &FONT_XS, "CPU", C_GRAY);
        for (uint32_t i = 0; i < 5u; i++)
            cv_rect(31 + (int32_t)i * 4, 34 - 2 - (int32_t)i * 2, 3, 4 + (int32_t)i * 2,
                    i < c ? (c >= 5u ? C_RED : c >= 4u ? C_AMB : C_HI) : C_DIM);
    }
    cv_text(120 - text_w(&FONT_M, name) / 2, 86, &FONT_M, name, C_HI);
    draw_wrapped(engine_desc(e), 10, 111, 220, 2u, 1, C_GRAY);
}

/* only the strip under the track's line (the steps moved, a flash, the cursor): not the whole screen */
static void draw_seq_grid(void)
{
    if (active_page == PAGE_HOME && !ui.step_mode) {   /* HOME's terricons: the whole page, the scene's foot under
                                                       * it; the level, in the band */
        const uint32_t now = plat_ms();
        cv_begin(240, 144, C_BLACK);
        draw_terricons(0, now);
        cv_blit(0, 36);
        cv_begin(240, HOME_FOOT, C_BLACK);
        draw_terricons(-144, now);
        cv_blit(0, 180);
        cv_begin(40, 8, C_BLACK);
        draw_level(0, 0);
        cv_blit(LEVEL_X, HOME_BAND_Y + LEVEL_Y);
        return;
    }
    if (IS_MIXER_PAGE(active_page)) {
        cv_begin(240, 144u - STRIP_Y, C_BLACK);
        if (active_page == PAGE_PAN)
            draw_pan_body(-STRIP_Y);
        else if (IS_SC_PAGE(active_page))
            draw_pistons(-STRIP_Y);
        else if (active_page == PAGE_MIX_FLT)
            draw_mix_flt_body(-STRIP_Y);
        else
            draw_mixer_body(-STRIP_Y);
        cv_blit(0, 36 + STRIP_Y);
    } else if (IS_FX_PAGE(active_page)) {    /* the lake, under the page's name */
        cv_begin(240, 144u - LAKE_Y, C_BLACK);
        draw_lake(-LAKE_Y, plat_ms());
        cv_blit(0, 36 + LAKE_Y);
    } else if (IS_ARP_PAGE(active_page)) {   /* the arp's ladder */
        cv_begin(240, 144u - ARP_Y, C_BLACK);
        draw_arp_body(-ARP_Y);
        cv_blit(0, 36 + ARP_Y);
    } else {                                 /* (step mode: under its knobs, and on into the page's foot) */
        cv_begin(240, 144u - SEQ_STRIP_Y, C_BLACK);
        draw_seq_body(-SEQ_STRIP_Y);
        cv_blit(0, 36 + SEQ_STRIP_Y);
        cv_begin(240, HOME_FOOT, C_BLACK);
        draw_seq_body(-144);
        cv_blit(0, 180);
    }
}
