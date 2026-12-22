/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GLO's pages drawn: GLO, MIDI, USB, SCREEN; and DEBUG.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* GLO: VOICES, VELOCITY and METRONOME as the other pages' knobs are drawn; the identity and the version below */
static void draw_glo(void)
{
    int32_t h, r, x = 8;
    uint32_t used = 0;
    char t[8];
    draw_dials(knob_row(&h, &r), 7u, 0);
    for (uint32_t k = 0; k < SYNTH_S_TRACKS; k++) {   /* the synth tracks' four voices: each's, the free */
        cv_text(x, 26, &FONT_T, TRACK_NAME[k], k == track_sel ? C_HI : C_GRAY);
        x += text_w(&FONT_T, TRACK_NAME[k]) + 3;
        int_text(set.trk_voices[k], t);
        cv_text(x, 26, &FONT_T, set.trk_voices[k] ? t : "OFF", set.trk_voices[k] ? C_WHITE : C_RED);
        x += text_w(&FONT_T, set.trk_voices[k] ? t : "OFF") + 10;
        used += set.trk_voices[k];
    }
    int_text((int32_t)(SYNTH_POLY_VOICES - used), t);
    cv_text(x, 26, &FONT_T, "FREE", C_GRAY);
    cv_text(x + text_w(&FONT_T, "FREE") + 3, 26, &FONT_T, t, C_WHITE);
    cv_text(8, 130, &FONT_XS, "ID", C_GRAY);
    cv_text(26, 130, &FONT_XS, FELUCCA_ID, C_WHITE);
    cv_text(150, 130, &FONT_XS, "VER", C_GRAY);   /* (K3 was the version until 0.24: METRONOME now) */
    cv_text(176, 130, &FONT_XS, APP_VERSION, C_WHITE);
}

/* GLO's MIDI: its knobs; above them every track's channel (the one selected lit, OFF a red dash), under them
 * what IN does */
static void draw_midi_page(void)
{
    int32_t h, r;
    char t[8];
    draw_dials(knob_row(&h, &r), 7u, 0);
    for (uint32_t k = 0; k < SYNTH_TRACKS; k++) {
        const int32_t x = 6 + (int32_t)k * 29;
        cv_text(x, 26, &FONT_T, TRACK_NAME[k], k == track_sel ? C_HI : C_GRAY);
        channel_text(set.midi_ch[k], t);
        if (!set.midi_ch[k])                 /* (OFF, as a dash: the knob says it) */
            t[0] = '-', t[1] = 0;
        cv_text(x + text_w(&FONT_T, TRACK_NAME[k]) + 2, 26, &FONT_T, t, set.midi_ch[k] ? C_WHITE : C_RED);
    }
    cv_text(8, 130, &FONT_XS, "IN", C_GRAY);
    if (set.midi_in == MIDI_IN_CHANNELS) {
        cv_text(26, 130, &FONT_XS, "A TRACK'S CHANNEL PLAYS IT, ELSE", C_WHITE);
        cv_text(26 + text_w(&FONT_XS, "A TRACK'S CHANNEL PLAYS IT, ELSE") + 4, 130, &FONT_XS, TRACK_NAME[track_sel], C_HI);
    } else {
        cv_text(26, 130, &FONT_XS, "EVERY CHANNEL PLAYS", C_WHITE);
        cv_text(26 + text_w(&FONT_XS, "EVERY CHANNEL PLAYS") + 4, 130, &FONT_XS, TRACK_NAME[track_sel], C_HI);
    }
}

/* GLO's USB: the computer's inputs, each track's (3..10) by its name, the mix on 1-2 (0.45: always; 0.42..0.44
 * had K1 AUDIO, STEREO or MULTI) */
static void draw_usb_page(void)
{
    char t[8];
    cv_text(8, 30, &FONT_XS, "USB AUDIO: THE COMPUTER'S INPUTS", C_GRAY);
    for (uint32_t k = 0; k < SYNTH_TRACKS; k++) {
        const int32_t x = 10 + (int32_t)(k % 4u) * 56, y = 56 + (int32_t)(k / 4u) * 26;
        int_text((int32_t)k + 3, t);
        cv_text(x, y, &FONT_B, t, C_WHITE);
        cv_text(x + text_w(&FONT_B, t) + 5, y + 2, &FONT_XS, TRACK_NAME[k], k == track_sel ? C_HI : C_GRAY);
    }
    cv_text(10, 112, &FONT_B, "1-2", C_WHITE);
    cv_text(10 + text_w(&FONT_B, "1-2") + 5, 114, &FONT_XS, "THE MIX", C_GRAY);
    cv_text(8, 130, &FONT_XS, "TRACKS DRY; THE COMPUTER PLAYS HERE TOO", C_GRAY);
}

/* GLO's BT (0.63): Bluetooth MIDI on or off (K1), the link in a word, the name a computer or a phone finds it by
 * ("Terykons XXXX": app.h BLE_DEVICE_NAME and this FM-1's four digits), and what to do next */
static void draw_bt_page(void)
{
    static const char *const WORD[] = {"", "STARTING", "WAITING", "CONNECTING", "CONNECTED", "FAILED"};
    static const char *const NEXT[] = {"K1 RIGHT: A COMPUTER OR A PHONE PLAYS IT",
                                       "THE RADIO IS STARTING",
                                       "PICK IT IN THE COMPUTER'S OR PHONE'S MIDI",
                                       "THE COMPUTER OR PHONE IS CONNECTING",
                                       "NOTES, CLOCK, PROGRAMS: AS OVER USB",
                                       "K1 LEFT AND RIGHT, OR RESTART THE FM-1"};
    static const char HEX[] = "0123456789ABCDEF";
    const uint32_t is = bt_link();
    const int id = plat_dev_id();
    char name[16];
    cv_text(8, 30, &FONT_XS, "K1: BLUETOOTH MIDI", C_GRAY);
    cv_text(10, 46, &FONT_B, is == BT_IS_OFF ? "OFF" : "ON", is == BT_IS_OFF ? C_WHITE : C_HI);
    cv_text(10 + text_w(&FONT_B, "OFF") + 10, 50, &FONT_S, WORD[is],
            is == BT_IS_FAILED ? C_RED : is == BT_IS_CONNECTED ? C_HI : C_GRAY);
    name[0] = 0;
    text_cat(name, "TERYKONS");
    if (id >= 0) {                           /* (no ID: the name's digits the radio's own, not known here) */
        const char d[6] = {' ', HEX[id >> 12 & 15], HEX[id >> 8 & 15], HEX[id >> 4 & 15], HEX[id & 15], 0};
        text_cat(name, d);
    }
    cv_text(8, 80, &FONT_XS, "NAME", C_GRAY);
    cv_text(8 + text_w(&FONT_XS, "NAME") + 8, 78, &FONT_S, name, is == BT_IS_OFF ? C_GRAY : C_WHITE);
    cv_text(8, 104, &FONT_XS, NEXT[is], C_WHITE);
    cv_text(8, 130, &FONT_XS, "SAVE KEEPS IT FOR THE NEXT START", C_GRAY);
}

/* GLO's DEMOS (0.57): the five (0.75), each with what it shows and its pattern: where it is (untouched), or where K1 would
 * put it; or (1.7) where the one of before 1.7 is, untouched: K3's. Marked what K2 picked: them all, or one's song; under
 * them what K1 loads */
static void draw_demos_page(void)
{
    char t[24];
    int8_t to[LOAD_MAX];
    demos_plan(to, DEMOS);
    int32_t x = 0;                           /* (what each shows: after the widest name) */
    for (uint32_t d = 0; d < DEMOS; d++)
        if (text_w(&FONT_S, DEMO_NAME[d]) > x)
            x = text_w(&FONT_S, DEMO_NAME[d]);
    x += 10 + 6;
    cv_text(8, 28, &FONT_XS, "K1 LOAD    K2 PICK    K3 UPDATE THE OLD", C_GRAY);
    for (uint32_t d = 0; d < DEMOS; d++) {
        const int32_t y = 43 + (int32_t)d * 16;   /* (0.75: five rows; 1.7: 16 apart, the song under them) */
        const int old = demo_at[d] < 0 && demo_old[d] >= 0;
        if (d == demo_pick || demo_pick == DEMOS)
            cv_rect(4, y - 1, 2, 13, C_HI);
        cv_text(10, y, &FONT_S, DEMO_NAME[d], C_WHITE);
        t[0] = 0;
        text_cat(t, demo_at[d] >= 0 ? "IN " : old ? "OLD IN " : to[d] >= 0 ? "INTO " : "NO ROOM");
        if (demo_at[d] >= 0 || old || to[d] >= 0)
            text_num(t, "", (demo_at[d] >= 0 ? demo_at[d] : old ? demo_old[d] : to[d]) + 1);
        const int32_t at = 230 - text_w(&FONT_XS, t);
        if (x + text_w(&FONT_XS, DEMO_SHOWS[d]) <= at - 4)   /* (what it shows, if it fits before where it goes) */
            cv_text(x, y + 2, &FONT_XS, DEMO_SHOWS[d], C_GRAY);
        cv_text(at, y + 2, &FONT_XS, t, demo_at[d] >= 0 ? C_HI : old || to[d] >= 0 ? C_WHITE : C_DIM);
    }
    const int all = demo_pick == DEMOS;
    uint32_t missing;
    const uint32_t need = demo_song_room(demo_pick, &missing);
    cv_text(10, 124, &FONT_S, all ? "THE FIVE DEMOS" : "ITS SONG", C_WHITE);
    t[0] = 0;
    if (!all) {
        const uint32_t s = FACTORY_SONG[demo_pick].seconds;
        text_num(t, "", s / 60u);
        text_num(t, s % 60u < 10u ? ":0" : ":", s % 60u);
        cv_text(x, 126, &FONT_XS, t, C_GRAY);
        t[0] = 0;
    }
    if (!all && song.s.n)
        text_cat(t, "SONG IN USE");
    else if (need || missing) {
        text_num(t, "", need ? need : missing);
        text_cat(t, need ? " MORE EMPTY" : missing == 1u ? " PATTERN" : " PATTERNS");
    } else
        text_cat(t, all ? "ALL IN" : "PATTERNS IN");
    cv_text(230 - text_w(&FONT_XS, t), 126, &FONT_XS, t, (!all && song.s.n) || need ? C_DIM : missing ? C_WHITE : C_HI);
}

/* GLO's SCREEN: K1 THEME, K2 SKY, K3 SHOW; under the knobs every palette's swatch in THEME's order, the one shown
 * framed (below the knobs' tiles, so a knob turning never redraws them) */
static void draw_screen_page(void)
{
    int32_t h, r;
    const int32_t y = knob_row(&h, &r) + h + 3;
    draw_dials(knob_row(&h, &r), 7u, 0);     /* (K3 SHOW since 0.44) */
    for (uint32_t i = 0; i < THEMES; i++) {  /* (0.46: eleven, 21 apart) */
        const palette_t *pl = &PALETTES[THEME_ORDER[i]];
        const int32_t x = 7 + (int32_t)i * 21;
        if (THEME_ORDER[i] == theme_palette())
            cv_rect(x - 2, y - 2, 22, 13, C_WHITE);
        cv_rect(x - 1, y - 1, 20, 11, C_BLACK);
        if (THEME_ORDER[i] == APP_MONO_PALETTE) {   /* (its ramp: dark, the hue, light) */
            cv_rect(x, y, 6, 9, RGB(96, 62, 14));
            cv_rect(x + 6, y, 6, 9, RGB(255, 176, 40));
            cv_rect(x + 12, y, 6, 9, RGB(255, 222, 170));
            continue;
        }
        cv_rect(x, y, 18, 5, pl->c[3]);
        cv_rect(x, y + 5, 18, 4, pl->c[4]);
    }
}

/* DEBUG times are microseconds; AVG/PEAK are the whole render's deadline usage.
 * CPU0 cannot run the UI until the audio ISR has joined CPU1, so this short lock
 * obtains a completed block without displaying half-updated worker results. */
static void debug_number(int32_t x, int32_t y, const char *label, uint32_t value, int percent)
{
    char t[16];
    int_text((int32_t)value, t);
    if (percent) text_cat(t, "%");
    cv_text(x, y, &FONT_T, label, C_GRAY);
    cv_text(x + 46, y, &FONT_T, t, C_WHITE);
}

static void draw_debug(void)
{
    grav_debug_t d;
    plat_audio_debug_t audio;
    uint32_t f = plat_lock();
    d = grav_debug;
    plat_unlock(f);
    plat_audio_debug(&audio);
    const uint32_t budget = audio.budget_us ? audio.budget_us : APP_BLOCK * 1000000u / 44100u;
    int on = 0, error = 0;
    uint32_t bad = 0, stack = 0;
#if FM1B_CPU2
    on = plat_cpu2_on();
    error = plat_cpu2_gave_up();
    bad = plat_cpu2_bad();
    stack = plat_cpu2_stack();
#endif
    debug_number(8, 24, "FPS", ui.fps, 0);
    cv_text(126, 24, &FONT_T, "CPU1", C_GRAY);
    cv_text(172, 24, &FONT_T, on ? (grav_dual_core ? "ON" : "IDLE") : "OFF", on ? C_HI : C_RED);
    debug_number(8, 36, "AVG", ui.cpu, 1);
    debug_number(126, 36, "PEAK", audio.peak_us * 100u / budget, 1);
    debug_number(8, 48, "SYN0", d.voice_us[0], 0);
    debug_number(126, 48, "SYN1", d.voice_us[1], 0);
    debug_number(8, 60, d.fx_core ? "FX1" : "FX0", d.fx_us, 0);   /* the effect's time, on CPU1 or CPU0 */
    debug_number(126, 60, "WAIT", d.wait_us, 0);
    debug_number(8, 72, "XRUN", plat_xruns() - ui.debug_xruns_base, 0);
    debug_number(126, 72, "SHED", d.shed, 0);
    debug_number(8, 84, "STEAL", d.steals, 0);
    debug_number(126, 84, "OVER", audio.overloads, 0);
    debug_number(8, 96, "VOICES", d.active, 0);
    debug_number(126, 96, "JOBS", d.jobs, 0);
    debug_number(8, 108, "MASK0", d.masks[0], 0);
    debug_number(126, 108, "MASK1", d.masks[1], 0);
    debug_number(8, 120, error ? "ERROR" : "BAD", error ? (uint32_t)error : bad, 0);
    debug_number(126, 120, "STACK", stack, 0);
    debug_number(8, 132, "MHZ", plat_cpu_396() ? 396u : 360u, 0);   /* this start's; the next one's if other */
    if (set.cpu != (uint8_t)plat_cpu_396())
        cv_text(126, 132, &FONT_T, set.cpu ? "NEXT 396" : "NEXT 360", C_HI);
    else
        debug_number(126, 132, "HOME", scene_us, 0);   /* HOME's scene, the last frame's (us) */
}                                            /* (K1 CORES, K2 RESET, K3 MHZ: the manual's; a line with them was
                                              * drawn at row 144 of the canvas's 144 until 0.63, never seen) */
