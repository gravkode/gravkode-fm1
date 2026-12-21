/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* HOME drawn (the scene), the show (SHOW: the tracks' steps scrolling while nothing is touched), the splash.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* HOME: the scene (ui/scene.c): the terricons in front of the mine's works, under the sky (until 0.45 a ridge
 * of their outlines; the effect's lake had it until 0.46) */
static void draw_terricons(int32_t dy, uint32_t now)
{
    scene_home(dy, now);
}

/* the show: playing, and no button, knob or key touched for SHOW's time (GLO's SCREEN, K3), the whole screen
 * a picture of the music, no words. Each step leaves a row of terricons, a track each in its colour, as high as the
 * track sounded in that step; the rows go back towards the horizon as the steps go on (one row a step: the rhythm a
 * range of hills going away), smaller and dimmer, the newest at the front growing as it plays. Over them HOME's sky
 * (SKY: the stars and the moon, the sun and the clouds, or none); the horizon glowing in the pattern's colour, a kick
 * flaring it; the pattern's number a moment as it comes (a chain: its patterns under it). A button or a knob ends it
 * and does what it does; the keys play on under it; stopping ends it */
#define SHOW_ROWS 24u                        /* the rows kept (the live one aside) */
#define SHOW_HZ 98                           /* the horizon's row */
#define SHOW_BN 6                            /* points up each slope of a row's terricon */
static struct {
    uint32_t at[SHOW_ROWS];                  /* when each row's step began */
    uint8_t lv[SHOW_ROWS][SEQ_TRACKS];       /* each track's height in it (200: a full level) */
    uint8_t head, n;                         /* the newest row, how many */
    uint32_t live_at, count, rows, frames;   /* the live row's step began; the sequencer's steps seen; rows and frames
                                              * (the tests) */
    uint32_t frame_at;                       /* the last frame (its own: the pages' strips keep theirs) */
    float acc[SEQ_TRACKS];                   /* the live row's: each track's loudest in its step so far, */
    float prev[SEQ_TRACKS];                  /* its level at the last frame, */
    uint8_t hit;                             /* and the tracks a note began on in it (a bit each) */
    uint8_t pattern;
    uint32_t pat_at;                         /* the pattern seen last, and when it came */
} sh;

static float show_step_ms(void)
{
    const uint32_t bpm = seq_bpm(&seq);
    return 15000.0f / (float)(bpm ? bpm : 120u);
}

/* a track's height in a row: a note begun in its step, its peak (its level, a quiet hi-hat's still a hill); else its
 * sound going on from before, low (the rhythm in the peaks, a pad a ridge under them) */
static float show_height(float level, int hit)
{
    return hit ? fm_maxf(level, 0.75f) : level * 0.45f;
}

static void show_begin(uint32_t now)         /* the plain at first: flat rows to the horizon */
{
    const float step = show_step_ms();
    memset(&sh, 0, sizeof sh);
    sh.n = SHOW_ROWS;
    sh.head = SHOW_ROWS - 1u;
    for (uint32_t j = 0; j < SHOW_ROWS; j++)
        sh.at[(sh.head + SHOW_ROWS - j) % SHOW_ROWS] = now - (uint32_t)((float)(j + 1u) * step);
    sh.live_at = now;
    sh.count = seq.count;
    sh.pattern = seq.pattern;
    sh.pat_at = now;
    ui.show = 1;
}

/* every frame of the show: the levels; a new step: the live row kept (a frame late for a few steps: each kept, their
 * times between), a new one begun */
static void show_track(uint32_t now)
{
    float a[SEQ_TRACKS];
    levels_update(now);
    if (seq.pattern != sh.pattern) {
        sh.pattern = seq.pattern;
        sh.pat_at = now;
    }
    for (uint32_t t = 0; t < SEQ_TRACKS; t++) {   /* (a note begun: the sequencer's, or a level jumping: a key's) */
        a[t] = seq.mute >> t & 1u ? 0.0f : fm_minf(ui.level[t], 1.2f);
        if (a[t] > 0.0f && ((int32_t)(ui.hit_at[t] - sh.live_at) >= 0 ||
                            (a[t] > sh.prev[t] + 0.12f && now - ui.hit_at[t] > 200u)))   /* (a step's note rising late:
                                                                                         * its own step's) */
            sh.hit |= (uint8_t)(1u << t);
        sh.prev[t] = a[t];
        sh.acc[t] = fm_maxf(sh.acc[t], a[t]);
    }
    const uint32_t c = seq.count;
    if (c == sh.count)
        return;
    const uint32_t k = c - sh.count > 4u ? 4u : c - sh.count;
    for (uint32_t j = 0; j < k; j++) {
        const uint32_t i = (sh.head + 1u) % SHOW_ROWS;
        sh.head = (uint8_t)i;
        sh.at[i] = sh.live_at + (now - sh.live_at) * j / k;
        for (uint32_t t = 0; t < SEQ_TRACKS; t++)
            sh.lv[i][t] = (uint8_t)(show_height(sh.acc[t], j == 0u && (sh.hit >> t & 1u)) * 200.0f + 0.5f);
        if (sh.n < SHOW_ROWS)
            sh.n++;
        sh.rows++;
    }
    sh.count = c;
    sh.live_at = now;
    sh.hit = 0;
    for (uint32_t t = 0; t < SEQ_TRACKS; t++)
        sh.acc[t] = a[t];
}

/* a row, age steps old (0: the front): its terricons on a line across, closer together, lower and dimmer the further
 * back; under each, the ground (what is behind it hidden) */
static void show_row(int32_t dy, float age, const float *lv, uint16_t ground, int day)
{
    if (age < 0.0f)
        age = 0.0f;
    if (age > (float)(SHOW_ROWS - 2u))
        return;
    const float z = 1.0f + 0.42f * age, s = 1.0f / (1.0f + 0.07f * (z - 1.0f)), fade = 1.0f - age / (float)(SHOW_ROWS - 2u);
    const int32_t by = SHOW_HZ + (int32_t)(138.0f / z + 0.5f) + dy, f = (int32_t)(256.0f * fade * fade);
    const int front = age < 2.5f;
    const uint16_t plain = mix565(ground, day ? RGB(150, 146, 140) : RGB(70, 84, 112), f * 3 / 4);
    int16_t px[2 * SHOW_BN + 1], py[2 * SHOW_BN + 1];
    int32_t from = 0;
    for (uint32_t t = 0; t < SEQ_TRACKS; t++) {
        const float cx = 120.0f + ((float)t - 3.5f) * 29.0f * s, hw = 13.0f * s, h = lv[t] * 70.0f / z;
        if (h < 1.0f)                        /* (silent: the plain goes on) */
            continue;
        for (int32_t i = 0; i <= 2 * SHOW_BN; i++) {   /* (HOME's ridge's until 0.45: a flat top, a terrace
                                                        * each side) */
            const float u = (float)i / (float)SHOW_BN - 1.0f, au = u < 0.0f ? -u : u;
            float y = h * (1.0f - au) * (1.0f - 0.06f * u * u);
            if (y > h * 0.88f)
                y = h * 0.88f;
            if (au > 0.55f && au < 0.7f && y < h * 0.45f - 1.0f)
                y = h * 0.45f - 1.0f;
            px[i] = (int16_t)(cx + hw * u + (u < 0.0f ? -0.5f : 0.5f));
            py[i] = (int16_t)((float)by - y + 0.5f);
        }
        cv_rect(from, by, px[0] - from, 1, plain);
        ground_under(px, py, 2u * SHOW_BN + 1u, by, ground);
        {
            const float l = fm_minf(lv[t], 1.0f);
            const int32_t lit = f * (int32_t)(100.0f + 156.0f * l) / 256;
            if (front)                       /* (the front's: a glow under it) */
                thick_line(px, py, 2u * SHOW_BN + 1u, mix565(ground, TRACK_HUE[t], lit / 3), 4);
            thick_line(px, py, 2u * SHOW_BN + 1u, mix565(ground, TRACK_HUE[t], lit), front ? 2 : 1);
        }
        from = px[2 * SHOW_BN] + 1;
    }
    cv_rect(from, by, 240 - from, 1, plain);
}

static void draw_show(int32_t dy, uint32_t now)
{
    const int day = set.sky == SKY_DAY;
    const uint16_t ground = day ? RGB(26, 24, 28) : C_BLACK, tint = TRACK_HUE[(sh.pattern * 3u) % SEQ_TRACKS];
    const int32_t hz = SHOW_HZ + dy;
    const float kick = sky_flare(LOOK_KICK, now, 160.0f), step = show_step_ms();
    if (hz > 0) {                            /* the sky, its glow down to the horizon */
        draw_sky(hz, dy, now);
        for (int32_t k = 1; k <= 18; k++) {
            const float g = 1.0f - (float)k / 19.0f;
            const uint16_t sky = sky_at(hz - k, hz);
            cv_rect(0, hz - k, 240, 1, mix565(sky, tint, (int32_t)(g * g * (50.0f + 130.0f * kick))));
        }
    }
    cv_rect(0, hz, 240, 240, ground);
    cv_rect(0, hz, 240, 1, mix565(ground, tint, 120 + (int32_t)(110.0f * kick)));
    for (uint32_t j = sh.n; j-- > 0;) {      /* the rows, the furthest first; the live one last, at the front */
        const uint32_t i = (sh.head + SHOW_ROWS - j) % SHOW_ROWS;
        float lv[SEQ_TRACKS];
        for (uint32_t t = 0; t < SEQ_TRACKS; t++)
            lv[t] = (float)sh.lv[i][t] * (1.0f / 200.0f);
        show_row(dy, (float)(now - sh.at[i]) / step, lv, ground, day);
        link_yield();                        /* (1.6: Link's packets meanwhile) */
    }
    {
        float lv[SEQ_TRACKS];
        for (uint32_t t = 0; t < SEQ_TRACKS; t++)
            lv[t] = show_height(sh.acc[t], sh.hit >> t & 1u);
        show_row(dy, (float)(now - sh.live_at) / step, lv, ground, day);
    }
    if (hz > 0 && now - sh.pat_at < 2400u) { /* the pattern's number as it comes, fading; a chain's patterns under it */
        const uint32_t since = now - sh.pat_at;
        const float a = fm_minf(1.0f, (float)since / 200.0f) * (since < 1400u ? 1.0f : (float)(2400u - since) / 1000.0f);
        const uint16_t sky = sky_at(40 + dy, hz);
        char t[8];
        t[0] = 'P';
        t[1] = (char)('0' + (sh.pattern + 1u) / 10u);
        t[2] = (char)('0' + (sh.pattern + 1u) % 10u);
        t[3] = 0;
        cv_text(120 - text_w(&FONT_L, t) / 2, 28 + dy, &FONT_L, t, mix565(sky, C_WHITE, (int32_t)(230.0f * a)));
        if (chain.playing && chain.n > 1u) {
            int32_t w = 0, x;
            for (uint32_t k = 0; k < chain.n; k++) {
                int_text((int32_t)chain.at[k] + 1, t);
                w += text_w(&FONT_XS, t) + (k ? 8 : 0);
            }
            x = 120 - w / 2;
            for (uint32_t k = 0; k < chain.n; k++) {
                int_text((int32_t)chain.at[k] + 1, t);
                cv_text(x, 64 + dy, &FONT_XS, t, mix565(sky, (int32_t)k == chain.pos ? tint : C_GRAY, (int32_t)(230.0f * a)));
                x += text_w(&FONT_XS, t) + 8;
            }
        }
    }
}

static void draw_show_frame(uint32_t now)    /* the whole screen, two canvases */
{
    cv_begin(240, 144, C_BLACK);
    draw_show(0, now);
    cv_blit(0, 0);
    cv_begin(240, 96, C_BLACK);
    draw_show(-144, now);
    cv_blit(0, 144);
    sh.frames++;
}

/* playing, nothing touched for SHOW's time, and nothing else on the screen to see: no step mode, no LOCK, no
 * recording, no list or splash, no step or button held, not DEBUG */
static int show_due(uint32_t now)
{
    /* (0.70: signed. The frame's now is taken before its input, and on the FM-1 the clock runs on through it: a knob
     * read a millisecond later left idle_at after now, the unsigned difference huge, and the show began again in the
     * frame that ended it, the knob turning under it) */
    return set.show != SHOW_OFF && set.show < SHOW_N && seq.playing && !ui.logo &&
           (int32_t)(now - ui.idle_at) >= (int32_t)SHOW_MS[set.show] &&
           !ui.step_mode && !ui.rec && !list_open() && !ui.splash_until && ui.step_held < 0 && !ui.btn &&
           active_page != PAGE_DEBUG && !IS_PERF(active_page);
}

#ifdef PLAT_HOST
#define LOGO_MS 0u                           /* (the simulator: the page at once, the tests' times as they were) */
#else
#define LOGO_MS 4000u                        /* the logo held until then, ms since power-on (0.70: 2200 before, the
                                              * splash itself drawn only after the flash's start: it went by unread) */
#endif

/* the splash at power-on (plat.h APP_SPLASH): the logo, five terricons in ink on paper (0.43.1: the teal
 * sun behind them gone), TERYKONS under them, the version under those (0.70: DEVELOPED BY GRAVCODE under it), kept
 * until LOGO_MS (app_frame). It is drawn before the settings and the theme are read: its own colours. Two bands of the
 * canvas (144 rows at most each) */
static void splash_heap(int16_t *px, int16_t *py, int32_t x, int32_t base, float h, int32_t half)
{                                            /* a terricon's outline, still: HOME's ridge's until 0.45 */
    for (uint32_t i = 0; i <= 2u * TC_N; i++) {
        const float u = (float)i / (float)TC_N - 1.0f, au = u < 0.0f ? -u : u;
        float y = (float)base - h * (1.0f - au) * (1.0f - 0.06f * u * u);
        if (y < (float)base - h * 0.88f)
            y = (float)base - h * 0.88f;
        if (au > 0.55f && au < 0.7f && y > (float)base - h * 0.45f + 2.0f)
            y = (float)base - h * 0.45f + 2.0f;
        px[i] = (int16_t)(x + (int32_t)((float)half * u + (u < 0.0f ? -0.5f : 0.5f)));
        py[i] = (int16_t)(y + 0.5f);
    }
}

static void splash_band(int32_t dy)          /* (dy: the band's top row less the screen's) */
{
    static const int8_t X[5] = {-60, -32, 0, 30, 58};
    static const uint8_t H[5] = {40, 60, 82, 56, 36}, ORDER[5] = {2, 1, 3, 0, 4};   /* (the tallest first) */
    const uint16_t paper = RGB(250, 244, 232), ink = RGB(36, 32, 40);
    const int32_t base = 134 + dy;
    int16_t px[2 * TC_N + 1], py[2 * TC_N + 1];
    const uint32_t n = 2u * TC_N + 1u;
    cv_rect(0, 0, 240, 240, paper);
    for (uint32_t o = 0; o < 5u; o++) {      /* the heaps, their gullies a paler ink */
        const uint32_t i = ORDER[o];
        const int32_t half = 26 + H[i] / 6;
        splash_heap(px, py, 120 + X[i], base, (float)H[i], half);
        ground_under(px, py, n, base, ink);
        for (int32_t k = -2; k <= 2; k++)
            if (k) {
                const uint32_t at = (uint32_t)((float)TC_N * (1.0f + 0.12f * (float)k) + 0.5f);
                cv_line(px[at], py[at] + 4, 120 + X[i] + (int32_t)(0.42f * (float)k * (float)half), base - 1,
                        mix565(ink, paper, 60));
            }
        thick_line(px, py, n, ink, 2);
    }
    cv_rect(30, base, 180, 2, ink);
    cv_text(120 - text_w(&FONT_L, "TERYKONS") / 2, 146 + dy, &FONT_L, "TERYKONS", ink);
    cv_text(120 - text_w(&FONT_XS, "SYNTHESIZER FOR THE M-VAVE FM-1") / 2, 182 + dy, &FONT_XS,
            "SYNTHESIZER FOR THE M-VAVE FM-1", RGB(150, 136, 118));
    {                                        /* the version; (0.70) who made it under it */
        const int32_t x = 120 - (text_w(&FONT_XS, "VERSION ") + text_w(&FONT_XS, APP_VERSION)) / 2;
        cv_text(x, 200 + dy, &FONT_XS, "VERSION", RGB(186, 172, 152));
        cv_text(x + text_w(&FONT_XS, "VERSION "), 200 + dy, &FONT_XS, APP_VERSION, ink);
        const int32_t d = 120 - (text_w(&FONT_XS, "DEVELOPED BY ") + text_w(&FONT_XS, "GRAVCODE")) / 2;
        cv_text(d, 218 + dy, &FONT_XS, "DEVELOPED BY", RGB(186, 172, 152));
        cv_text(d + text_w(&FONT_XS, "DEVELOPED BY "), 218 + dy, &FONT_XS, "GRAVCODE", ink);
    }
}

void app_splash(void)
{
    cv_begin(240, 144, RGB(250, 244, 232));
    splash_band(0);
    cv_blit(0, 0);
    cv_begin(240, 96, RGB(250, 244, 232));
    splash_band(-144);
    cv_blit(0, 144);
}
