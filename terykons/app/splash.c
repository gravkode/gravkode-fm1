/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* HOME drawn (the scene), the splash.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* HOME: the scene (ui/scene.c): the terricons in front of the mine's works, under the sky (until 0.45 a ridge
 * of their outlines; the effect's lake had it until 0.46) */
static void draw_terricons(int32_t dy, uint32_t now)
{
    scene_home(dy, now);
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
