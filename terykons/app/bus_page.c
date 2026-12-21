/* SPDX-License-Identifier: MPL-2.0
 * (1.4) FX's GLUE and EQ, 240 x 120. GLUE: a pit's pressure gauge, how many decibels the mix is squeezed by now, and
 * the last seconds of it as a seam between two layers of rock, thinner and hotter the harder they press. EQ: its
 * curve, a ridge from 20 Hz to 20 kHz, the three bands on it */
#define SEAM_N 55u                       /* columns, two pixels each */
#define GAUGE_DB 20.0f                   /* the gauge's end */
static struct {
    uint8_t seam[SEAM_N], hot;           /* the reduction, a quarter of a decibel each, the newest last */
    float needle;
} bus_ui;

/* the pages' frame: 1 to draw it again */
static int bus_moving(void)
{
    if (active_page == PAGE_EQ) {        /* (its curve as a knob goes, fourth and all, and once it is let be) */
        uint8_t hot = 0;
        for (uint32_t i = 0; i < 4u; i++)
            hot |= (uint8_t)((knob_since(i) < 450u) << i);
        const int turned = hot || hot != bus_ui.hot;
        bus_ui.hot = hot;
        return turned;
    }
    const float db = grav_glue_db * (float)bus_knob[BUS_MIX] * 0.01f;
    uint32_t any = 0;
    for (uint32_t i = 0; i + 1u < SEAM_N; i++)
        any |= bus_ui.seam[i] = bus_ui.seam[i + 1u];
    bus_ui.seam[SEAM_N - 1u] = (uint8_t)fm_minf(db * 4.0f + 0.5f, 255.0f);
    bus_ui.needle += (db - bus_ui.needle) * (db > bus_ui.needle ? 0.7f : 0.35f);
    if (bus_ui.needle < 0.02f) bus_ui.needle = 0.0f;
    return any || bus_ui.seam[SEAM_N - 1u] || bus_ui.needle > 0.0f;
}

static void gauge_point(float db, int32_t r, int32_t *x, int32_t *y)   /* on the gauge's 270 degrees, from its middle */
{
    const float at = fm_clampf(db, 0.0f, GAUGE_DB) * (48.0f / GAUGE_DB);
    const uint32_t i = at >= 47.0f ? 47u : (uint32_t)at;
    const float f = at - (float)i, k = (float)r / 127.0f;
    const float dx = ((float)DIAL_POINT[i][0] * (1.0f - f) + (float)DIAL_POINT[i + 1u][0] * f) * k;
    const float dy = ((float)DIAL_POINT[i][1] * (1.0f - f) + (float)DIAL_POINT[i + 1u][1] * f) * k;
    *x = (int32_t)(dx + (dx < 0 ? -0.5f : 0.5f));
    *y = (int32_t)(dy + (dy < 0 ? -0.5f : 0.5f));
}

static void glue_draw(int32_t y)
{
    const int on = bus_knob[BUS_GLUE] && bus_knob[BUS_MIX];
    const uint16_t ink = RGB(10, 12, 17), rust = RGB(143, 66, 34), gold = RGB(255, 184, 25), face = RGB(27, 28, 33);
    const uint16_t rock = RGB(58, 52, 50), vein = RGB(82, 73, 68), coal = RGB(20, 20, 24);
    const int32_t cx = 58, cy = y + 60;
    int32_t x0, y0, x1, y1;
    char t[12];
    cv_rect(0, y, 240, 120, ink);
    miner_disc(cx, cy, 52, rust);
    miner_disc(cx, cy, 50, gold);
    miner_disc(cx, cy, 47, rust);
    miner_disc(cx, cy, 45, face);
    for (uint32_t i = 0; i <= 8u; i++) { /* every 2.5 dB; its number every 5 */
        const float db = 2.5f * (float)i;
        gauge_point(db, 42, &x0, &y0);
        gauge_point(db, i & 1u ? 38 : 35, &x1, &y1);
        cv_line(cx + x0, cy + y0, cx + x1, cy + y1, db >= 15.0f ? C_HI : C_WHITE);
        if (i & 1u)
            continue;
        gauge_point(db, 27, &x0, &y0);
        int_text((int32_t)db, t);
        cv_text(cx + x0 - text_w(&FONT_T, t) / 2, cy + y0 - 5, &FONT_T, t, C_GRAY);
    }
    tenths_text((int32_t)(bus_ui.needle * 10.0f + 0.5f), t);
    cv_text(cx - text_w(&FONT_XS, t) / 2, cy + 18, &FONT_XS, t, on ? C_WHITE : C_DIM);
    cv_text(cx - text_w(&FONT_T, "DB") / 2, cy + 31, &FONT_T, "DB", C_GRAY);
    gauge_point(bus_ui.needle, 36, &x1, &y1);
    gauge_point(bus_ui.needle, -8, &x0, &y0);
    for (int32_t i = 0; i < 2; i++) {    /* two pixels wide, across the way it points */
        const int32_t ox = y1 * y1 > x1 * x1 ? i : 0, oy = i - ox;
        cv_line(cx + x0 + ox, cy + y0 + oy, cx + x1 + ox, cy + y1 + oy, on ? C_HI : C_DIM);
    }
    miner_disc(cx, cy, 5, rust);
    miner_disc(cx, cy, 3, gold);
    for (uint32_t i = 0; i < SEAM_N; i++) {   /* the seam: open 64 pixels, half that at 6 dB */
        const float db = 0.25f * (float)bus_ui.seam[i];
        const int32_t x = 122 + 2 * (int32_t)i, half = (int32_t)(32.0f * fm_db2lin(-db) + 0.5f), top = cy - half, foot = cy + half;
        cv_rect(x, y + 6, 2, top - y - 6, rock);
        cv_rect(x, foot, 2, y + 114 - foot, rock);
        for (int32_t j = 5; top - j > y + 6; j += 9 + (j & 3)) {   /* the rock's layers, moving with it */
            cv_rect(x, top - j, 2, 1, vein);
            cv_rect(x, foot + j - 1, 2, 1, vein);
        }
        cv_rect(x, top, 2, 2 * half, mix565(coal, C_AMB, on ? 40 + (int32_t)fm_minf(db * 16.0f, 200.0f) : 24));
        cv_rect(x, top, 2, 1, on ? C_HI : C_DIM);
        cv_rect(x, foot - 1, 2, 1, on ? C_HI : C_DIM);
    }
}

static int32_t eq_y(float db, int32_t y) { return y + 54 - (int32_t)(fm_clampf(db, -15.0f, 15.0f) * 3.2f + (db < 0 ? -0.5f : 0.5f)); }
static int32_t eq_x(float hz) { return 12 + (int32_t)(fm_log2f(hz * 0.05f) * 21.5745f + 0.5f); }   /* 20 Hz: 12, 20 kHz: 227 */

static void eq_draw(int32_t y)
{
    static const struct { uint16_t hz; const char *name; } MARK[] = {{50, ""}, {100, "100"}, {200, ""}, {500, ""}, {1000, "1K"},
                                                                     {2000, ""}, {5000, ""}, {10000, "10K"}};
    const uint16_t ink = RGB(10, 12, 17), coal = RGB(26, 27, 33), grid = RGB(36, 37, 44);
    const grav_bus_t bus = current_bus();
    const int32_t zero = eq_y(0.0f, y), foot = y + 104;
    uint8_t ridge[108];                      /* (its height at each 2 px, worked out once: the fill, then the line) */
    cv_rect(0, y, 240, 120, ink);
    for (int32_t x = 12; x <= 227; x += 2) {   /* the ridge, and what it adds or takes against 0 dB */
        const int32_t h = eq_y(grav_bus_response(&bus, 20.0f * fm_exp2f((float)(x - 12) * 0.04635104f)), y);
        ridge[(x - 12) / 2] = (uint8_t)(h - y);
        const int32_t w = x == 227 ? 1 : 2, a = h < zero ? h : zero, b = h < zero ? zero : h;
        cv_rect(x, h, w, foot - h, coal);
        cv_rect(x, a, w, b - a, mix565(ink, h < zero ? C_AMB : C_GRAY, 70));
    }
    for (uint32_t i = 0; i < sizeof MARK / sizeof *MARK; i++) {
        const int32_t x = eq_x((float)MARK[i].hz);
        for (int32_t j = y + 6; j < foot; j += 4)
            cv_rect(x, j, 1, 1, C_LINE);
        if (MARK[i].name[0])
            cv_text(x - text_w(&FONT_T, MARK[i].name) / 2, y + 107, &FONT_T, MARK[i].name, C_GRAY);
    }
    for (int32_t db = -12; db <= 12; db += 6)
        cv_rect(12, eq_y((float)db, y), 216, 1, db ? grid : C_DIM);
    for (int32_t x = 14; x <= 227; x += 2) { /* its line, over the grid */
        const int32_t was = y + ridge[(x - 14) / 2], h = y + ridge[(x - 12) / 2];
        cv_line(x - 2, was, x, h, C_HI);
        cv_line(x - 2, was + 1, x, h + 1, C_HI);
    }
    const float hz[3] = {EQ_LOW_HZ, grav_bus_freq(bus.freq), EQ_HIGH_HZ};
    for (uint32_t k = 0; k < 3u; k++) {  /* the bands; the one turned larger */
        const int32_t x = eq_x(hz[k]), h = eq_y(grav_bus_response(&bus, hz[k]), y);
        const int hot = knob_since(k) < 450u || (k == 1u && knob_since(3u) < 450u);
        miner_disc(x, h, hot ? 6 : 4, ink);
        miner_disc(x, h, hot ? 5 : 3, bus.band[k] || hot ? C_WHITE : C_GRAY);
        miner_disc(x, h, hot ? 3 : 1, bus.band[k] || hot ? C_HI : ink);
    }
}

static void bus_draw(int32_t y)
{
    if (active_page == PAGE_EQ)
        eq_draw(y);
    else
        glue_draw(y);
}
