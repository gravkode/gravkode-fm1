/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The header and the bottom band: a message, a name fitted, the load, the track's line, the tabs, each page's
 * band, the battery, the page drawn.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* the bottom band's message: a moment's (app_say), the preset's state, an import failed; 0: none. Shorter if it
 * would be wider than w */
static uint8_t band_wide;                /* a message too long for its band's room: the band's width, its CPU not drawn */
#define BAND_ROOM 224                    /* (from x 8 to the screen's edge, less 8) */

static int band_message(char *m, int32_t w)
{
    m[0] = 0;
    if (preset_import_failed) text_cat(m, "PRESET IMPORT: REBOOT TO RETRY");
    else if (ui.msg_until && plat_ms() < ui.msg_until) {
        text_cat(m, ui.msg[0]);
        if (ui.msg[1][0]) { text_cat(m, " "); text_cat(m, ui.msg[1]); }
        if (text_w(&FONT_T, m) > BAND_ROOM) {   /* (the second half is mostly what to do: STOP TO SAVE, TO ERASE) */
            m[0] = 0;
            text_cat(m, ui.msg[0]);
        }
    } else if (preset_dirty)
        text_cat(m, preset_write_req ? "PRESET PENDING: STOP / RELEASE" : "PRESET UNSAVED: TAP SAVE");
    band_wide = text_w(&FONT_T, m) > w;
    return m[0] != 0;
}

/* a name in `room` px at x, y (FONT_XS's top): FONT_XS, else the smaller FONT_T, else FONT_T cut (until 0.54 a
 * long preset's name ran into VOL) */
static void text_fit(int32_t x, int32_t y, int32_t room, const char *s, uint16_t c)
{
    char t[24];
    uint32_t n = 0;
    if (text_w(&FONT_XS, s) <= room) {
        cv_text(x, y, &FONT_XS, s, c);
        return;
    }
    while (s[n] && n + 1u < sizeof t) {
        t[n] = s[n];
        n++;
    }
    t[n] = 0;
    while (n > 1u && text_w(&FONT_T, t) > room)
        t[--n] = 0;
    cv_text(x, y + 2, &FONT_T, t, c);
}

/* A fault stays visible until DEBUG reset. The label also works in mono. */
static const char *cpu_label(void)
{
    return ui.xruns ? "XR" : ui.shed ? "SH" : ui.peak_pct >= 90u ? "PK" : "CPU";
}

static uint16_t cpu_ink(void)
{
    return ui.xruns ? C_RED : ui.shed ? RGB(255, 144, 30) :
           ui.peak_pct >= 90u ? RGB(255, 220, 48) : C_HI;
}

static void draw_cpu(int32_t x, int32_t y)   /* the render's load; red once a render ran late (heard: a crackle) */
{
    char t[8];
    if (band_wide) {                         /* (a long message over it, for its moment) */
        band_wide = 0;
        return;
    }
    cv_text(x, y, &FONT_XS, cpu_label(), C_GRAY);
    int_text((int32_t)(ui.peak_pct >= 90u ? ui.peak_pct : ui.cpu), t);
    text_cat(t, "%");
    cv_text(x + 26, y, &FONT_XS, t, cpu_ink());
}

/* the track's line, its top at y: the track and its engine; MUTE or SOLO after them (0.26: muted, or another soloed;
 * 0.26.1: SOLO). Small, under the tabs (the page's name was there; the track's line in FONT_S above until 0.49) */
static void draw_track_line(int32_t y)
{
    const char *e = grav_engine_name(engine_shown());   /* (0.51: a step's held, its sound's) */
    int32_t x = 8;
    cv_text(x, y, &FONT_XS, TRACK_NAME[track_sel], C_WHITE);
    x += text_w(&FONT_XS, TRACK_NAME[track_sel]) + 5;
    cv_text(x, y, &FONT_XS, e, C_HI);
    x += text_w(&FONT_XS, e) + 8;
    if (seq.mute >> track_sel & 1u)
        cv_text(x, y, &FONT_XS, "MUTE", C_RED);
    else if (ui.solo >> track_sel & 1u)
        cv_text(x, y, &FONT_XS, "SOLO", C_HI);
}

/* one tab: the page's name, the open one filled in the theme's colour */
static void draw_tab(int32_t x, int32_t y, int32_t w, const char *t, int on)
{
    if (on)
        cv_rect(x, y, w, 16, C_HI);
    cv_text(x + (w - text_w(&FONT_XS, t)) / 2, y + 1, &FONT_XS, t, on ? C_BLACK : C_GRAY);
}

/* the tabs, their top at y: the pages of the open page's button (EDIT's the sound's, GLO's six, FX's three ...),
 * the open one filled, a line under them. All alike wide (a third of the line at most) when every name fits; else each
 * as wide as its name (the room left shared out, while all fit), and past the line's width a window round the open
 * one, its place of how many at the right */
static void draw_tabs(int32_t y)
{
    char t[24];
    uint32_t at;
    const uint32_t n = tab_count(active_page, &at);
    const int32_t eq = 232 / (int32_t)(n < 3u ? 3u : n);
    int fits = 1;
    cv_rect(4, y + 16, 232, 1, C_LINE);
    for (uint32_t i = 0; i < n && fits; i++) {
        tab_name(active_page, i, t);
        fits = text_w(&FONT_XS, t) + 4 <= eq;
    }
    if (fits) {
        for (uint32_t i = 0; i < n; i++) {
            tab_name(active_page, i, t);
            draw_tab(4 + (int32_t)i * eq, y, eq - 2, t, i == at);
        }
        return;
    }
    int32_t sum = 0;                         /* (0.57) not in equal widths: each as wide as its name, what is left
                                              * shared out, if all fit so (GLO's six) */
    for (uint32_t i = 0; i < n; i++) {
        tab_name(active_page, i, t);
        sum += text_w(&FONT_XS, t) + 6;
    }
    if (sum <= 232) {
        const int32_t more = (232 - sum) / (int32_t)n;
        for (uint32_t i = 0, x = 4; i < n; i++) {
            tab_name(active_page, i, t);
            const int32_t w = text_w(&FONT_XS, t) + 6 + more;
            draw_tab((int32_t)x, y, w - 2, t, i == at);
            x += (uint32_t)w;
        }
        return;
    }
    const uint32_t lit = at;                 /* (0.51: past the last, a step's sound without it: none, the window at
                                              * its end) */
    if (at >= n)
        at = n - 1u;
    int_text(lit < n ? at + 1u : 0u, t);     /* the window's: 12/57 at the right */
    text_num(t, "/", n);
    const int32_t right = 232 - text_w(&FONT_T, t) - 6;
    cv_text(236 - text_w(&FONT_T, t), y + 3, &FONT_T, t, C_GRAY);
#define TAB_W(i) (tab_name(active_page, (i), t), text_w(&FONT_XS, t) + 12)
    uint32_t s = at, e = at + 1u;
    int32_t w = TAB_W(at) + 2;
    if (s > 0u && w + TAB_W(s - 1u) + 2 <= right - 10) /* the one before, seen */
        w += TAB_W(--s) + 2;
    while (e < n && w + TAB_W(e) + 2 <= right - 10)
        w += TAB_W(e++) + 2;
    while (s > 0u && w + TAB_W(s - 1u) + 2 <= right - 10)
        w += TAB_W(--s) + 2;
    int32_t x = 4;
    if (s > 0u) {                            /* more before: a mark */
        cv_text(x, y + 1, &FONT_XS, "<", C_DIM);
        x += 9;
    }
    for (uint32_t i = s; i < e; i++) {
        const int32_t tw = TAB_W(i);
        draw_tab(x, y, tw, t, i == lit);
        x += tw + 2;
    }
#undef TAB_W
    if (e < n)                               /* and after */
        cv_text(x + 1, y + 1, &FONT_XS, ">", C_DIM);
}

/* SEQ's bottom band (step mode): the track's line (0.28: its knobs at the page's top); under it PLAY or STOP, REC and its step / STEP / a MIDI clock in,
 * the pattern and the next one (blinking), the preset unsaved, the load. A moment's message (OCTAVE, PATTERN, the
 * volume ...) over the left of that line */
static void draw_seq_band(void)
{
    char t[48];
    const int32_t y = 8;                     /* (0.30.1: one line; the track's engine in the header, its name in the
                                              * rows) */
    if ((ui.msg_until && plat_ms() < ui.msg_until) || preset_import_failed) {
        band_message(t, 160);
        cv_text(8, y + 2, &FONT_T, t, preset_import_failed ? C_HI : C_GRAY);
    } else if (plat_ms() - ui.vol_at < 1300u && ui.vol_at) {
        cv_text(8, y, &FONT_XS, "VOL", C_GRAY);
        int_text((int32_t)(plat_master() * 100u / 4096u), t);
        text_cat(t, "%");
        cv_text(36, y, &FONT_XS, t, C_HI);
    } else {
        cv_text(8, y, &FONT_XS, seq.playing ? "PLAY" : "STOP", seq.playing ? C_HI : C_GRAY);
        if (ui.rec) {                        /* REC and its step; recording live: LIVE (and the metronome's state) */
            cv_text(48, y, &FONT_XS, "REC", C_RED);
            if (seq.playing && ui.shown_count) {   /* counting in: the beats to come */
                t[0] = 'I'; t[1] = 'N'; t[2] = ' ';
                int_text(ui.shown_count, t + 3);
                cv_text(74, y, &FONT_XS, t, C_HI);
            } else if (seq.playing)
                cv_text(74, y, &FONT_XS, ui.erasing ? "ERASE" : "LIVE", ui.erasing ? C_HI : C_WHITE);
            else {
                int_text(ui.rec_pos + 1, t);
                cv_text(74, y, &FONT_XS, t, C_WHITE);
            }
        } else if (ui.step_mode == 2) {      /* the track alone: its name, NOTES (a drum's: STEPS) */
            cv_text(48, y, &FONT_XS, TRACK_NAME[track_sel], seq.mute >> track_sel & 1u ? C_RED : TRACK_HUE[track_sel]);
            cv_text(48 + text_w(&FONT_XS, "S1") + 4, y + 2, &FONT_T, SYNTH_IS_DRUM(track_sel) ? "STEPS" : "NOTES", C_HI);
        } else if (ui.step_mode)
            cv_text(48, y, &FONT_XS, "STEP", C_HI);
        else if (seq.ext || seq.lk)
            cv_text(48, y, &FONT_XS, seq.lk ? "LINK" : "CLOCK", C_WHITE);
        t[0] = 'P';                          /* the pattern; the next one, blinking */
        int_text(seq.pattern + 1, t + 1);
        cv_text(104, y, &FONT_XS, t, C_WHITE);
        if (seq.next != SEQ_NO_PATTERN && (plat_ms() / 250u) & 1u) {
            t[0] = '>';
            int_text(seq.next + 1, t + 1);
            cv_text(104 + text_w(&FONT_XS, "P16") + 2, y, &FONT_XS, t, C_HI);
        }
        if (preset_dirty)
            cv_text(144, y + 2, &FONT_T, preset_write_req ? "PENDING" : "UNSAVED", C_HI);
    }
    draw_cpu(178, y);
}

/* HOME's bottom band: the selected track (S3) and its engine, its state (MUTE, SOLO) and the load;
 * its sound's name, large (a * once it is changed). A moment's message (TEMPO 120 ...) or the count-in in its place */
static void draw_home_band(void)
{
    char t[48], n[24];
    const uint32_t tr = track_sel;
    cv_text(8, 1, &FONT_XS, TRACK_NAME[tr], C_HI);
    cv_text(28, 3, &FONT_T, grav_engine_name(*track_engine(tr)), C_DIM);
    const char *const state = track_state(tr);
    cv_text(186 - text_w(&FONT_XS, state), 1, &FONT_XS, state, state[0] == 'S' ? C_HI : C_RED);   /* (ending clear of CPU) */
    {                                        /* CPU over the level, their edges in line */
        char c[8];
        int_text((int32_t)(ui.peak_pct >= 90u ? ui.peak_pct : ui.cpu), c);
        text_cat(c, "%");
        cv_text(LEVEL_X, 1, &FONT_XS, cpu_label(), C_GRAY);
        cv_text(LEVEL_X + 40 - text_w(&FONT_XS, c), 1, &FONT_XS, c, cpu_ink());
    }
    draw_level(LEVEL_X, LEVEL_Y);
    if (ui.shown_count) {                    /* counting in: the beats to come */
        t[0] = 'I'; t[1] = 'N'; t[2] = ' ';
        int_text(ui.shown_count, t + 3);
        cv_text(8, 16, &FONT_S, t, C_RED);
        return;
    }
    if (band_message(t, 186)) {              /* a moment's message: its first word small, the rest a little larger */
        band_wide = 0;                       /* (two lines' fonts here, its own room) */
        const int two = !preset_import_failed && ui.msg_until && plat_ms() < ui.msg_until && ui.msg[1][0];
        const int32_t x = two ? 14 + text_w(&FONT_XS, ui.msg[0]) : 8;
        if (two && x + text_w(&FONT_XS, ui.msg[1]) > 186) {   /* (1.6.1: too long for one line: it ran into the level) */
            cv_text(8, 14, &FONT_T, ui.msg[0], C_GRAY);
            cv_text(8, 23, &FONT_T, ui.msg[1], C_HI);
        } else if (two) {
            const int small = x + text_w(&FONT_S, ui.msg[1]) > 186;
            cv_text(8, 17, &FONT_XS, ui.msg[0], C_GRAY);
            cv_text(x, small ? 17 : 16, small ? &FONT_XS : &FONT_S, ui.msg[1], C_HI);
        } else
            cv_text(8, 17, text_w(&FONT_XS, t) <= 178 ? &FONT_XS : &FONT_T, t, C_HI);
        return;
    }
    n[0] = 0;                                /* its sound: the preset's name, * once changed (0.29.2: smaller) */
    text_cat(n, preset_label(tr));
    if (preset_id[tr] == PRESET_CUSTOM && n[0] == 'C')   /* (none loaded: the engine's name) */
        n[0] = 0, text_cat(n, grav_engine_name(*track_engine(tr)));
    cv_text(8, 16, text_w(&FONT_S, n) <= 186 ? &FONT_S : &FONT_XS, n, C_WHITE);
}

/* LOCK's strip: the selected track's 16 steps on the white keys, a cell each: on in its colour, locked marked
 * white, held white, past its length dark; the one playing lighter */
static void draw_lock_strip(int32_t y)
{
    const uint16_t hue = TRACK_HUE[track_sel];
    for (uint32_t i = 0; i < SEQ_PAGE; i++) {
        const uint32_t s = ui.view_page * SEQ_PAGE + i;
        const int32_t x = 8 + (int32_t)i * 10 + (int32_t)(i / 4u) * 2;
        const int held = ui.lock_held >> i & 1u, locks = seq_lock_mask(&seq.pat, track_sel, s, 0) != 0;
        uint16_t c = s >= TRK.length ? C_LINE : TRK.step[s].on ? mix565(C_BLACK, hue, 170) : RGB(30, 30, 38);
        if (seq.playing && seq.step[track_sel] == (int32_t)s)
            c = mix565(c, C_WHITE, 90);
        cv_rect(x, y, 8, 8, held ? C_WHITE : c);
        if (locks)
            cv_rect(x + 2, y + 2, 4, 4, held ? C_BLACK : C_WHITE);
    }
}

/* the mixer's bottom band: its knobs, small; under them how the keys act here, or a moment's message;
 * the load */
static void draw_mixer_band(void)
{
    char t[48];
    const int32_t y = 43;
    draw_chips(CHIP_Y, 15u, 0);              /* (a page's missing ones: KNOB_NONE; 1.7: PAN's and FILTER's K4, the
                                              * track's VOL since 0.70, showed only while it was turned) */
    if (band_message(t, 160))
        cv_text(8, y + 2, &FONT_T, t, preset_import_failed ? C_HI : C_GRAY);
    else if (ui.step_mode && ui.lock_held)   /* a step held as SEL went down: the steps (0.35..0.52 LOCK's) */
        draw_lock_strip(y + 2);
    else
        cv_text(8, y + 2, &FONT_T, "WHITE 1-8 MUTE  BLACK 1-8 SOLO", C_GRAY);
    draw_cpu(178, y);
}

/* (1.5) SONG's bottom band: its knobs, small; what the buttons do, or a moment's message; the load */
static void draw_song_band(void)
{
    char t[48];
    draw_chips(CHIP_Y, 15u, 0);
    if (!band_message(t, 160)) {
        t[0] = 0;
        text_cat(t, "BLACK 1-8 MUTE  OCT+ ADD  OCT- DEL");
    }
    cv_text(8, 45, &FONT_T, t, C_GRAY);
    draw_cpu(178, 43);
}

/* the page's state, in the bottom band's first line: a sound page's EDIT (0.46; HOME before), TEMPO's HOME */
static void draw_status(int32_t y)
{
    if (active_page == PAGE_DEBUG) {
        debug_number(8, y, "KNOB", ui.turn_ms, 0);
        debug_number(126, y, "MAX MS", ui.turn_max, 0);
    } else if (active_page == PAGE_PATTERN) {       /* (1.3) */
        cv_text(8, y + 2, &FONT_T, "HOME  NEXT TAB", C_GRAY);
        cv_text(232 - text_w(&FONT_T, "HOME + SEQ  UNDO"), y + 2, &FONT_T, "HOME + SEQ  UNDO", C_GRAY);
    } else if (active_page == PAGE_TEMPO) {         /* (0.38: its keys tap) */
        cv_text(8, y + 2, &FONT_T, "HOME  NEXT TAB", C_GRAY);
        cv_text(232 - text_w(&FONT_T, "ANY KEY  TAP TEMPO"), y + 2, &FONT_T, "ANY KEY  TAP TEMPO", C_GRAY);
    } else if (IS_SOUND_PAGE(active_page)) {   /* (0.50: as GLO's, FX's, ARP's) */
        cv_text(8, y + 2, &FONT_T, "EDIT  NEXT TAB", C_GRAY);
        const char *jump = grav_controls_fm(engine_shown()) ?
            (ui.fm_deep[track_sel] ? "EDIT + K4  QUICK" : "EDIT + K4  DEEP") : "EDIT + SELECT  JUMP";
        cv_text(232 - text_w(&FONT_T, jump), y + 2, &FONT_T, jump, C_DIM);
    }
}

/* the effect's bottom band: its controls, small (as the mixer's); under them ECHO's TIME, its note value
 * and in ms at the tempo, or a moment's message; whether the effect is on; the load */
static void draw_fx_band(void)
{
    char t[48];
    const int32_t y = 43;
    draw_chips(CHIP_Y, 15u, 0);
    if (band_message(t, 116))
        cv_text(8, y + 2, &FONT_T, t, preset_import_failed ? C_HI : C_GRAY);
    else if (active_page == PAGE_MASTER)
        cv_text(8, y, &FONT_XS, master_color[0] && master_color[2] ? "MASTER SAT" : "MASTER BYPASS", C_WHITE);
    else if (IS_BUS_PAGE(active_page))       /* (1.4) */
        cv_text(8, y, &FONT_XS, active_page == PAGE_EQ ? (bus_eq_on() ? "MASTER EQ" : "EQ FLAT") :
                bus_knob[BUS_GLUE] && bus_knob[BUS_MIX] ? "MASTER GLUE" : "GLUE BYPASS", C_WHITE);
    else {
        const uint32_t i = (uint32_t)fx_params[FX_ECHO_TIME];
        cv_text(8, y, &FONT_XS, "ECHO", C_GRAY);
        cv_text(44, y, &FONT_XS, grav_echo_time_name(i), C_WHITE);
        int_text((int32_t)(grav_echo_seconds(i, (float)seq_bpm(&seq)) * 1000.0f + 0.5f), t);
        text_cat(t, " MS");
        cv_text(44 + text_w(&FONT_XS, grav_echo_time_name(i)) + 8, y, &FONT_XS, t, C_GRAY);
    }
    if (!band_wide) {                        /* (a long message over FX ON too) */
        cv_text(128, y, &FONT_XS, "FX", C_GRAY);
        cv_text(146, y, &FONT_XS, fx_wanted() ? "ON" : "OFF", fx_wanted() ? C_HI : C_WHITE);
    }
    draw_cpu(178, y);
}

/* the ARP pages' bottom band: their knobs, small; under them the track and its arp's state (the notes held,
 * HOLD keeping them), or a moment's message; the load */
static void draw_arp_band(void)
{
    char t[48];
    const int32_t y = 43;
    const seq_arp_t *a = arp_of(track_sel);
    draw_chips(CHIP_Y, 15u, 0);
    if (band_message(t, 160))
        cv_text(8, y + 2, &FONT_T, t, preset_import_failed ? C_HI : C_GRAY);
    else if (IS_VARY_PAGE(active_page)) {    /* (1.2) */
        cv_text(8, y, &FONT_XS, TRACK_NAME[track_sel], TRACK_HUE[track_sel]);
        cv_text(32, y + 2, &FONT_T, random_amount(0) || random_amount(1) || random_amount(2) ||
                (active_page == PAGE_EUCLID && euclid_value(EU_HITS)) ? "HOME + SEQ: UNDO" :
                active_page == PAGE_EUCLID ? "K1: HITS SPREAD OVER K2" : "K1 K2 K3: VARY ITS STEPS", C_GRAY);
    } else if (!SYNTH_IS_DRUM(track_sel)) {
        cv_text(8, y, &FONT_XS, TRACK_NAME[track_sel], TRACK_HUE[track_sel]);
        if (active_page == PAGE_KEYS)        /* (1.12) */
            cv_text(32, y + 2, &FONT_T, chord_short(track_sel) ? "CHORD: K4, MORE VOICES" : !scale_type() ? "K2: SCALE  K3: CHORD" :
                    "WHITE KEYS: THE SCALE", C_GRAY);
        else if (arp_mode(track_sel) == SEQ_ARP_OFF)
            cv_text(32, y, &FONT_XS, "ARP OFF", C_GRAY);
        else {
            cv_text(32, y, &FONT_XS, "HELD", C_GRAY);
            int_text(a->n, t);
            cv_text(32 + text_w(&FONT_XS, "HELD") + 6, y, &FONT_XS, t, C_WHITE);
            if (a->latched)
                cv_text(92, y, &FONT_XS, "HOLD", C_HI);
        }
    }
    draw_cpu(178, y);
}

/* the header's battery: a rounded 26x14 body and its terminal; three levels (none invented between), a bolt on USB
 * power, empty when unknown */
static void draw_battery(int batt)
{
    const int32_t bx = 202, by = 9;
    cv_rect(bx + 2, by, 22, 1, C_GRAY);
    cv_rect(bx + 2, by + 13, 22, 1, C_GRAY);
    cv_rect(bx, by + 2, 1, 10, C_GRAY);
    cv_rect(bx + 25, by + 2, 1, 10, C_GRAY);
    cv_rect(bx + 1, by + 1, 1, 1, C_GRAY);
    cv_rect(bx + 24, by + 1, 1, 1, C_GRAY);
    cv_rect(bx + 1, by + 12, 1, 1, C_GRAY);
    cv_rect(bx + 24, by + 12, 1, 1, C_GRAY);
    cv_rect(bx + 26, by + 5, 3, 4, C_GRAY);
    if (batt == 4) {
        cv_line(bx + 14, by + 2, bx + 10, by + 7, RGB(0, 255, 0));
        cv_line(bx + 10, by + 7, bx + 15, by + 7, RGB(0, 255, 0));
        cv_line(bx + 15, by + 7, bx + 11, by + 12, RGB(0, 255, 0));
    } else if (batt > 0 && batt <= 3)
        cv_rect(bx + 3, by + 3, batt * 7, 8, batt == 3 ? RGB(0, 255, 0) : batt == 2 ? RGB(255, 200, 0) : C_RED);
}

/* (1.13) the selected track's name, filled, at (x, y): 30 x 26; a frame while it is silent (its MUTE, another's SOLO, the
 * song's row) */
static void draw_badge(int32_t x, int32_t y)
{
    const char *n = TRACK_NAME[track_sel];
    const int off = seq.mute >> track_sel & 1u, d = SYNTH_IS_DRUM(track_sel);   /* (1.14: a drum's round) */
    const felucca_font_t *const f = d ? &FONT_B : &FONT_M;
    track_mark(track_sel, x, y - d, 30, 26 + 3 * d, C_HI);
    if (off)
        track_mark(track_sel, x + 2, y + 2 - d, 26, 22 + 3 * d, C_BLACK);
    cv_text(x + 15 - text_w(f, n) / 2, y + 1 + 4 * d, f, n, off ? C_HI : C_BLACK);
}

/* the header: the track (1.13: on every page) and its engine; the song's tempo in the middle (the theme's colour: a MIDI clock in's, leading); the pattern
 * and PLAY (a triangle), STOP (a square) or REC (a red dot); LOCK mode's padlock; the battery */
static void draw_header(void)
{
    char t[4];
    cv_begin(240, 32, C_BLACK);
    const int live = perf.on || active_page == PAGE_LIVE;
    draw_badge(4, 3);
    cv_text(38, 3, &FONT_T, live ? "LIVE" : SYNTH_IS_DRUM(track_sel) ? "DRUM" : "SYNTH", C_HI);   /* (1.14) its kind */
    text_fit(38, 14, 54, grav_engine_name(engine_shown()), sound_shown() ? C_HI : C_WHITE);   /* (a step held with a
                                                             * sound of its own: that one's, lit) */
    {
        const int32_t w = text_w(&FONT_B, ui.bpm_text) + 3 + text_w(&FONT_T, "BPM"), x = 120 - w / 2;
        cv_text(x, 6, &FONT_B, ui.bpm_text, ui.shown_ext ? C_HI : C_WHITE);
        cv_text(x + w - text_w(&FONT_T, "BPM"), 10, &FONT_T, "BPM", C_GRAY);
    }
    t[0] = 'P';
    t[1] = (char)('0' + (seq.pattern + 1u) / 10u);
    t[2] = (char)('0' + (seq.pattern + 1u) % 10u);
    t[3] = 0;
    cv_text(150, 8, &FONT_XS, t, C_WHITE);
    if (parts_own())                         /* (1.3) something of its own: what a knob turns may be the pattern's */
        cv_rect(152 + text_w(&FONT_XS, t), 9, 4, 4, C_HI);
    if (seq.next != SEQ_NO_PATTERN) {
        t[0] = '>';
        int_text(seq.next + 1, t + 1);
        cv_text(150, 21, &FONT_T, t, C_HI);
    }
    if (ui.rec || song.rec) {
        for (int32_t r = 0; r < 9; r++) {
            const int32_t h = r < 2 || r > 6 ? (r == 0 || r == 8 ? 3 : 7) : 9;
            cv_rect(180 + r, 15 - h / 2, 1, h, C_RED);
        }
    } else if (seq.playing) {
        for (int32_t k = 0; k < 9; k++)
            cv_rect(180 + k, 11 + k / 2, 1, 9 - (k / 2) * 2, C_HI);
    } else
        cv_rect(180, 11, 8, 8, C_GRAY);
    if (ui.step_mode) {                      /* step mode on: four steps, on every page (0.49..0.52 LOCK
                                              * mode's padlock) */
        for (int32_t i = 0; i < 4; i++)      /* (a grid of four, one off) */
            cv_rect(191 + (i & 1) * 5, 10 + (i >> 1) * 5, 4, 4, i == 3 ? C_GRAY : C_HI);
    }
    draw_battery(plat_battery());
    cv_blit(0, 0);
}

/* the page: the track and its engine above it (HOME's terricons name it in the bottom band), FREEZE and MUTE or SOLO on
 * every page; then the page's own, and a splash or a list over it */
#include "live_view.c"

static void draw_page(void)
{
    cv_begin(240, 144, C_BLACK);
    ui.live_w = 0;                           /* (none, unless a page draws one) */
    if (page_covered()) {                    /* (1.13: the track's card, CLEAR: the whole page theirs) */
        if (ui.clear_until)
            draw_clear();
        else
            draw_tracks();
        cv_blit(0, 36);
        return;
    }
    if (active_page != PAGE_HOME && active_page != PAGE_LIVE)   /* (HOME's terricons: named in the bottom band; step mode too, 0.28) */
        draw_tabs(2);                        /* (0.50; the track's line until 0.49: under them now, on the knobs' pages) */
    if (active_page == PAGE_LIVE)
        perf_draw();
    else if (active_page == PAGE_GLO)
        draw_glo();
    else if (active_page == PAGE_MIDI)
        draw_midi_page();
    else if (active_page == PAGE_USB)
        draw_usb_page();
    else if (active_page == PAGE_BLE)
        draw_bt_page();
    else if (active_page == PAGE_BT_AUDIO)
        draw_phones_page();
    else if (active_page == PAGE_LINK)
        draw_link_page();
    else if (active_page == PAGE_DEMOS)
        draw_demos_page();
    else if (active_page == PAGE_SCREEN)
        draw_screen_page();
    else if (active_page == PAGE_DEBUG)
        draw_debug();
    else if (active_page == PAGE_PATTERN)
        draw_pattern_page();
    else if (active_page == PAGE_SONG)
        draw_song_page();
    else if (active_page == PAGE_HOME)
        draw_seq();
    else if (IS_SC_PAGE(active_page))
        draw_pistons(0);
    else if (active_page == PAGE_MIXER)
        draw_mixer_body(0);
    else if (active_page == PAGE_PAN)
        draw_pan_body(0);
    else if (active_page == PAGE_MIX_FLT)
        draw_mix_flt_body(0);
    else if (IS_FX_PAGE(active_page))        /* the lake; its knobs small, in the bottom band */
        draw_fx_page();
    else if (IS_ARP_PAGE(active_page))       /* the arp's ladder; its knobs small, in the bottom band */
        draw_arp_page();
    else
        draw_knobs();
    uint32_t n;
    if (ui.splash_until && tab_list(active_page, &n) == TABS_GLO)
        cv_rect(0, 138, 240, 6, C_BLACK);     /* (1.7: a GLO page's last line is half under the splash: the other half too) */
    if (ui.splash_until)
        draw_splash();
    if (list_open())
        ui.live_w = 0;                       /* (a list over it: no live area) */
    if (ui.patterns_until || ui.home_shown)
        draw_patterns();
    if (ui.preset_shown)
        draw_preset_slots();
    if (pb.open)
        draw_preset_browser();
    if (ui.hint && ui.hint != HINT_STEP)
        draw_hint();
    cv_blit(0, 36);
}

/* the bottom band's last MIDI message in, and where from */
static void draw_midi_in(void)
{
    char h[12];
    midi_in_text(h);
    cv_text(8, 41, &FONT_XS, "MIDI IN", C_GRAY);
    cv_text(56, 41, &FONT_XS, midi_in_port(), C_HI);
    cv_text(86, 41, &FONT_XS, h, C_WHITE);
}

static void draw_browser_band(void)          /* (1.14) its foot, in the bottom band's place */
{
    static const char *const KEY[3] = {"PRESET", "OCT-  OCT+", "HOME+SEQ"}, *const DOES[3] = {"NEXT SOUND", "OTHER KIND", "PUT IT BACK"};
    char t[40];
    cv_begin(240, 60, C_BLACK);
    cv_rect(8, 0, 224, 1, C_LINE);
    for (int32_t i = 0; i < 3; i++) {
        const int32_t y = 5 + i * 18, w = text_w(&FONT_XS, KEY[i]) + 8;
        cv_rect(8, y, w, 16, C_GRAY);
        cv_rect(9, y + 1, w - 2, 14, C_BLACK);
        cv_text(12, y, &FONT_XS, KEY[i], C_WHITE);
        t[0] = 0;
        if (!i && pb.step) {                 /* a step's sound: STEP 3 (+ the others held) */
            uint8_t st[SEQ_PAGE];
            const uint32_t h = steps_held(st);
            if (h && st[0] == SEQ_STEP_ALL)  /* (0.63: SEQ held, the pattern's sound of the track) */
                text_cat(t, "ALL STEPS");
            else
                text_num(t, "STEP ", h ? st[0] + 1 : 0);
            if (h > 1u)
                text_num(t, " +", (int32_t)h - 1);
        } else
            text_cat(t, DOES[i]);
        if (!i) {
            text_num(t, "   ", pb.at + 1);
            text_num(t, "/", pb.shown);
        }
        const int full = i == 2 && pb.full && band_message(t, 148);   /* (LOCKS FULL, 16 SOUNDS A PATTERN) */
        cv_text(84, y, &FONT_XS, t, full ? C_RED : !i && pb.step ? C_HI : C_GRAY);
    }
    cv_blit(0, 180);
}

/* the bottom band: HOME's, SEQ's and the mixer's own; else the page's state (draw_status), the octave, the sound's
 * preset, the volume; a message, the last MIDI message in or DEBUG's queue; the load. No keys drawn: the FM-1's own
 * are under the screen */
static void draw_bottom(void)
{
    char t[48];
    if (pb.open) {                            /* (1.14) */
        draw_browser_band();
        return;
    }
    if (active_page == PAGE_HOME) {           /* HOME, step mode: the page's foot, then a band 32
                                              * high */
        cv_begin(240, HOME_FOOT, C_BLACK);
        if (page_covered())
            ;                                /* (1.13: no hills cut off under a card) */
        else if (ui.step_mode)
            draw_seq_body(-144);
        else
            draw_terricons(-144, plat_ms());
        cv_blit(0, 180);
        cv_begin(240, 240 - HOME_BAND_Y, C_BLACK);
        if (ui.step_mode)
            draw_seq_band();
        else
            draw_home_band();
        cv_blit(0, HOME_BAND_Y);
        return;
    }
    cv_begin(240, 60, C_BLACK);
    if (active_page != PAGE_LIVE)
        cv_rect(8, 0, 224, 1, C_LINE);
    if (active_page == PAGE_LIVE)
        perf_footer();
    else if (IS_MIXER_PAGE(active_page))
        draw_mixer_band();
    else if (IS_FX_PAGE(active_page))
        draw_fx_band();
    else if (IS_ARP_PAGE(active_page))
        draw_arp_band();
    else if (active_page == PAGE_SONG)
        draw_song_band();
    else {
        if (ui.step_mode) {                  /* the steps for the keys, in the page's state's place (0.53: step
                                              * mode's; LOCK mode's until 0.52) */
            draw_lock_strip(4);
            cv_text(184, 2, &FONT_XS, "STEP", C_HI);
        } else
            draw_status(6);
        octave_text(t);
        cv_text(8, 23, &FONT_XS, "OCT", C_GRAY);
        cv_text(34, 23, &FONT_XS, t, C_HI);
        {                                    /* a step held with a sound of its own: STEP and its name */
            const step_sound_t *o = sound_shown();
            const char *n = o ? preset_title(&user_presets, o->engine, o->drum, o->id) : 0;
            cv_text(62, 23, &FONT_XS, o ? "STEP" : "PRESET", C_GRAY);
            text_fit(o ? 92 : 106, 23, 174 - (o ? 92 : 106), o ? (n ? n : "--") : preset_label(track_sel), C_HI);
        }
        if (band_message(t, 170))
            cv_text(8, 43, &FONT_T, t, preset_dirty || preset_import_failed ? C_HI : C_GRAY);
        else if (active_page == PAGE_DEBUG)
            debug_number(8, 43, "QUEUE", synth_queue_overflows, 0);
        else if (midi_count)
            draw_midi_in();
        cv_text(178, 23, &FONT_XS, "VOL", C_GRAY);
        int_text((int32_t)(plat_master() * 100u / 4096u), t);
        text_cat(t, "%");
        cv_text(204, 23, &FONT_XS, t, C_HI);
        draw_cpu(178, 41);
    }
    cv_blit(0, 180);
}
