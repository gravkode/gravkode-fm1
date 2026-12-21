/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Over a page: SEQ's and EDIT's hints, SAVE's slots, the presets' browser, the tracks (SELECT), ALGO's splash; SEQ's
 * strip alone.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* SEQ's or EDIT's hint: its title, what letting go does ("": nothing), and its rows, a control and what it does
 * with the button held. SEQ: a white key the LENGTH, REC the track cleared, OCT-/+ the track copied and pasted
 * (0.77), K2 (where TEMPO, SWING, LENGTH are) every track's swing and K3 the track doubled or halved (0.77); EDIT: a
 * white key its step's locks cleared, SELECT the sound's pages, and where the locks are; (1.2) a step held first, then
 * EDIT: the knobs' (HINT_STEP) */
#define HINT_ROWS 5u
static uint32_t hint_rows(const char **title, const char **go, const char *key[HINT_ROWS], const char *what[HINT_ROWS],
                          char *clr)
{
    uint32_t n = 0;
    if (ui.hint == HINT_SEQ) {
        *title = "SEQ HELD";
        *go = ui.rec ? "" : !ui.step_mode ? "STEP MODE" : active_page != PAGE_HOME ? "THE GRID" :
              ui.step_mode == 1 ? "THE TRACK" : "STEP MODE OFF";
        clr[0] = 0;
        text_cat(clr, "CLEAR ");
        text_cat(clr, TRACK_NAME[track_sel]);
        key[n] = "KEY", what[n++] = "LENGTH";
        key[n] = "REC", what[n++] = clr;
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
    char clr[12], t[200];
    const uint32_t n = hint_rows(&title, &go, key, what, clr);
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
    char clr[12];
    const uint32_t n = hint_rows(&title, &go, key, what, clr);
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
        char n[8];
        const uint32_t h = steps_held(st);
        t[0] = 0;
        if (h && st[0] == SEQ_STEP_ALL)      /* (0.63: SEQ held, the pattern's sound of the track; "STEP 256") */
            text_cat(t, "ALL STEPS");
        else {
            text_cat(t, "STEP ");
            int_text(h ? st[0] + 1 : 0, n);
            text_cat(t, n);
            if (h > 1u) {
                text_cat(t, " +");
                int_text((int32_t)h - 1, n);
                text_cat(t, n);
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
        char n[8];
        int_text(at+1, t);
        text_cat(t, "/");
        int_text(shown, n);
        text_cat(t, n);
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
            (id >= PRESET_OPEN ? "OPEN" : "CLOSED") : PRESET_CATEGORY[preset_category(e, id, name)];   /* (0.51: the
                                                                     * track's own: its preset) */
        cv_text(226 - text_w(&FONT_T, cat), y + 2, &FONT_T, cat, sel ? C_HI : C_DIM);
    }
    cv_text(12, 128, &FONT_T, pb.step ? "OCT+ ALL / ENGINE    OCT- CANCEL" :
            "EDIT+PRESET JUMP   OCT+ MODE   OCT- BACK", C_GRAY);
}

/* SELECT turned: the four tracks for a moment, over the page; the selected one lit */
static void draw_tracks(void)
{
    cv_rect(4, 20, 232, 8 * 14 + 6, C_LINE);
    cv_rect(5, 21, 230, 8 * 14 + 4, C_BLACK);
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        const int32_t y = 23 + (int32_t)t * 14;
        const int sel = t == track_sel;
        if (sel)
            cv_rect(7, y, 226, 14, C_HI);
        cv_text(12, y + 1, &FONT_XS, TRACK_NAME[t], sel ? C_BLACK : C_WHITE);
        cv_text(42, y + 1, &FONT_XS, grav_engine_name(*track_engine(t)), sel ? C_BLACK : C_HI);
        cv_rect(142, y + 1, 20, 12, C_BLACK);   /* its icon, small (the list is where a track is picked) */
        icon_box(t, 143, y + 1, 18, 12, 1);
        cv_text(170, y + 1, &FONT_XS, track_voices_text(t), sel ? C_BLACK : C_GRAY);
        {                                    /* (0.62) its voices' share of the render, as it plays (where the
                                              * platform measures the load: the footer's CPU; the simulator none) */
            char p[8];
            const int32_t pct = ui.cpu ? (int32_t)(grav_track_load[t] + 0.5f) : 0;
            p[0] = 0;
            if (pct > 0) {
                int_text(pct > 99 ? 99 : pct, p);
                text_cat(p, "%");
            } else
                text_cat(p, "-");
            cv_text(229 - text_w(&FONT_XS, p), y + 1, &FONT_XS, p, sel ? C_BLACK : pct >= 25 ? C_RED : C_GRAY);
        }
    }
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
        char t[12], n[6];
        const int drum = SYNTH_IS_DRUM(track_sel);
        int_text((int32_t)grav_engine_rank(drum, e) + 1, t);
        text_cat(t, " / ");
        int_text(drum ? 6 : GRAV_ENGINE_COUNT, n);
        text_cat(t, n);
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
        if (active_page == PAGE_RANDOM)
            draw_random(-ARP_Y, plat_ms());
        else
            draw_arp_ladder(-ARP_Y, plat_ms());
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
