/* SPDX-License-Identifier: MPL-2.0 */
/* HOME's scene, as docs/brand/scene.html drew it (chosen 2026-12-18, layout B): the terricons in front of a
 * mine's works. Two rows of spoil heaps on the plain, the synths' (S1..S4) big in front, the drums' (D1..D4) smaller
 * behind in the haze, each as high as its track sounds, its rocks in stripes down its slopes, its rim in the track's
 * colour, its gullies lit by its notes; behind them on the horizon a brick chimney, a small headframe, the conveyor
 * gallery, the big headframe (its two sheaves turning in time while playing), the ropes down to the winding house.
 * By day the photograph's colours (steel, red sheaves, brick, smoke); by night the same, darkened and blued, a moonlit
 * rim on their sides towards the moon, the house's windows lit, a yellow ribbon through the sky moved by the synths.
 * The sky, its stars, moon, sun and clouds: draw_sky.
 * Included by app.c (its canvas, settings and tracks). */


#define SC_GROUND 124                        /* the horizon (from the scene's top, the page's row 36): the works on it */
#define SC_BACK 150                          /* the drums' heaps' feet */
#define SC_FRONT 172                         /* the synths': the scene's foot */

typedef struct {
    float r, g, b;
} sc_rgb;

static inline sc_rgb sc_c(float r, float g, float b)
{
    sc_rgb p = {r, g, b};
    return p;
}
static inline sc_rgb sc_from(uint16_t c)
{
    return sc_c((float)((c >> 11) << 3), (float)(((c >> 5) & 63u) << 2), (float)((c & 31u) << 3));
}
static inline sc_rgb sc_mix(sc_rgb a, sc_rgb b, float t)
{
    return sc_c(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t);
}
static inline sc_rgb sc_mul(sc_rgb a, float k) { return sc_c(a.r * k, a.g * k, a.b * k); }
static inline int32_t sc_byte(float v) { return v <= 0.0f ? 0 : v >= 255.0f ? 255 : (int32_t)v; }
static inline uint16_t sc_565(sc_rgb p) { return RGB(sc_byte(p.r), sc_byte(p.g), sc_byte(p.b)); }
/* by night a thing keeps its colour, darkened and blued (as the heaps); the moon's light on its edges */
static inline sc_rgb sc_night(sc_rgb p) { return sc_mix(sc_mul(p, 0.75f), sc_c(40, 60, 120), 0.2f); }
#define SC_MOON sc_c(150, 175, 220)
#define SC_LAMP RGB(255, 210, 63)

static int32_t sc_dy;                        /* the canvas drawn: the scene's row y is its row y + sc_dy */
static inline int sc_row(int32_t y) { return (uint32_t)(y + sc_dy) < cv_h; }
static inline void sc_set(int32_t x, int32_t y, uint16_t c) { cv_pset(x, y + sc_dy, c); }
static void sc_blend(int32_t x, int32_t y, uint16_t c, float a)   /* c over what is there, a 0..1 */
{
    if (a <= 0.0f || !sc_row(y) || (uint32_t)x >= cv_w)
        return;
    cv_pset(x, y + sc_dy, a >= 1.0f ? c : mix565(cv_get(x, y + sc_dy), c, (int32_t)(a * 256.0f)));
}
static void sc_line(float x0, float y0, float x1, float y1, uint16_t c)
{
    cv_line((int32_t)(x0 + 0.5f), (int32_t)(y0 + 0.5f) + sc_dy, (int32_t)(x1 + 0.5f), (int32_t)(y1 + 0.5f) + sc_dy, c);
}
static void sc_disc(float cx, float cy, float r, uint16_t c, float a)
{
    for (int32_t y = (int32_t)(cy - r); y <= (int32_t)(cy + r) + 1; y++)
        for (int32_t x = (int32_t)(cx - r); x <= (int32_t)(cx + r) + 1; x++) {
            const float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy;
            if (dx * dx + dy * dy <= r * r)
                sc_blend(x, y, c, a);
        }
}

/* a sprite (ui/scene_sprites.h) with its top left at (x0, y0); n: 0 day .. 1 night. house: the winding house (its
 * windows lit by night, one now and then dark) */
static inline uint32_t sc_px(const scene_sprite_t *s, int32_t x, int32_t y)
{
    if ((uint32_t)x >= s->w || (uint32_t)y >= s->h)
        return 0;
    if (!scene_art)
        return 0;                            /* (1.10: not in the flash: app/beside.c) */
    const uint8_t b = scene_art[s->at + (uint32_t)y * ((s->w + 1u) / 2u) + (uint32_t)x / 2u];
    return x & 1 ? b & 15u : b >> 4;
}
static void sc_sprite(const scene_sprite_t *s, int32_t x0, int32_t y0, float n, int house, uint32_t now)
{
    static const uint8_t WIN[5][2] = {{26, 29}, {35, 38}, {44, 48}, {54, 58}, {62, 65}};   /* the long wall's, rows
                                                                                         * 17..27 */
    uint16_t day[16], night[16], rim[16];
    for (uint32_t k = 1; k < 16u; k++) {
        const sc_rgb p = sc_from(s->pal[k]), q = sc_night(p);
        day[k] = s->pal[k];
        night[k] = sc_565(sc_mix(p, q, n));
        rim[k] = sc_565(sc_mix(p, sc_mix(q, SC_MOON, 0.28f), n));
    }
    for (int32_t y = 0; y < (int32_t)s->h; y++) {
        if (!sc_row(y0 + y))
            continue;
        for (int32_t x = 0; x < (int32_t)s->w; x++) {
            const uint32_t i = sc_px(s, x, y);
            if (!i)
                continue;
            uint16_t c = n <= 0.0f ? day[i] : !sc_px(s, x + 1, y) || !sc_px(s, x, y - 1) ? rim[i] : night[i];
            if (house && n > 0.0f && y >= 17 && y <= 27) {
                const sc_rgb p = sc_from(day[i]);
                for (uint32_t w = 0; w < 5u; w++)
                    if (x >= WIN[w][0] && x <= WIN[w][1] && p.r + p.g + p.b < 230.0f) {
                        const int lit = (ic_hash(w * 7u + now / 4000u) & 1023u) > 300u;
                        c = mix565(day[i], lit ? SC_LAMP : RGB(40, 56, 90), (int32_t)(n * 256.0f));
                    }
            }
            sc_set(x0 + x, y0 + y, c);
        }
    }
}

static void sc_wheel(float cx, float cy, float r, float a, uint16_t c)   /* a sheave: its rim, eight spokes, its hub */
{
    for (int32_t y = (int32_t)(cy - r) - 2; y <= (int32_t)(cy + r) + 2; y++)
        for (int32_t x = (int32_t)(cx - r) - 2; x <= (int32_t)(cx + r) + 2; x++) {
            const float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy * dy);
            if (fm_fabsf(d - r) <= 0.75f && sc_row(y))
                sc_set(x, y, c);
        }
    for (uint32_t k = 0; k < 8u; k++) {
        const float an = a + (float)k * 0.7853982f;
        sc_line(cx, cy, cx + fm_cosf(an) * (r - 1.0f), cy + fm_sinf(an) * (r - 1.0f), c);
    }
    for (int32_t y = -1; y <= 1; y++)
        if (sc_row((int32_t)cy + y))
            for (int32_t x = -1; x <= 1; x++)
                sc_set((int32_t)cx + x, (int32_t)cy + y, c);
}

/* the yellow ribbon through the night sky, from row y0, bend rows of a rise, its ripples wave of HOME's: the synths'
 * level moves it */
static void sc_ribbon(uint32_t now, float y0, float bend, float wave)
{
    const float time = (float)(now % 600000u);
    const float lv = (ui.level[0] + ui.level[1] + ui.level[2] + ui.level[3]) * 0.25f;
    float py = 0.0f;
    for (int32_t x = 0; x < 240; x++) {
        const float fx = (float)x;
        const float y = y0 - bend * fm_sinf(fx / 240.0f * 3.1415927f * 1.3f + 0.4f) +
                        wave * (3.0f + 6.0f * lv) * fm_sinf(fx / 15.0f - time / 180.0f) * fm_sinf(fx / 240.0f * 3.1415927f);
        if (x) {
            const int32_t a = (int32_t)(py < y ? py : y), b = (int32_t)(py < y ? y : py);
            for (int32_t yy = a; yy <= b; yy++)
                sc_blend(x, yy, SC_LAMP, 0.95f);
            sc_blend(x, a - 1, SC_LAMP, 0.25f);
            sc_blend(x, b + 1, SC_LAMP, 0.25f);
        }
        py = y;
    }
}

/* the works on the horizon (the scene's sprites, their places as in docs/brand/scene.html, 26 rows up) */
static float sc_turn;                        /* the sheaves' angle: an eighth of a turn a quarter note, playing */
static void sc_works(float n, uint32_t now)
{
    const uint16_t steel = n > 0.0f ? RGB(70, 82, 112) : RGB(46, 50, 60);
    const uint16_t red = sc_565(sc_mix(sc_c(196, 52, 40), sc_night(sc_c(196, 52, 40)), n));
    {                                        /* the chimney, brick, white bands at its top; smoke by day */
        const int32_t chx = 34, cht = 38;
        for (int32_t y = cht; y < SC_GROUND; y++) {
            if (!sc_row(y))
                continue;
            const float t = (float)(y - cht) / (float)(SC_GROUND - cht), hw = 3.0f + 2.2f * t;
            const int band = (y - cht) / 9 % 2 == 0 && y < cht + 30;
            const int32_t xa = (int32_t)(chx - hw + 0.5f), xb = (int32_t)(chx + hw + 0.5f);
            for (int32_t x = xa; x <= xb; x++) {
                const sc_rgb col = band ? sc_c(214, 214, 206)
                                        : sc_mix(sc_c(150, 72, 52), sc_c(96, 50, 40), ((float)x - chx + hw) / (2.0f * hw));
                const sc_rgb q = x == xb ? sc_mix(sc_night(col), SC_MOON, 0.28f) : sc_night(col);
                sc_set(x, y, sc_565(sc_mix(col, q, n)));
            }
        }
        if (n < 1.0f)
            for (uint32_t i = 0; i < 7u; i++) {
                float age = (float)(now % 900000u) / 900.0f + (float)i / 7.0f;
                age -= fm_floorf(age);
                const float x = (float)chx + 4.0f + age * 34.0f, y = (float)cht - 4.0f - age * 22.0f + fm_sinf(age * 6.0f + (float)i) * 2.0f;
                sc_disc(x, y, 2.5f + age * 5.0f, RGB(228, 230, 232), (1.0f - n) * 0.45f * (1.0f - age));
            }
    }
    sc_sprite(&HEADFRAME_SMALL, 64, SC_GROUND + 10 - (int32_t)HEADFRAME_SMALL.h, n, 0, now);
    {                                        /* the conveyor gallery, up to the big headframe's left leg */
        const float x0 = 92.0f, y0 = 136.0f, x1 = 129.0f, y1 = 84.0f;
        sc_line(x0, y0, x1, y1, steel);
        sc_line(x0, y0 - 7.0f, x1, y1 - 7.0f, steel);
        for (uint32_t i = 0; i <= 6u; i++) {
            const float t = (float)i / 6.0f, x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t;
            sc_line(x, y, x, y - 7.0f, steel);
            if (i % 2u == 0u && i < 6u)
                sc_line(x, y, x, 142.0f, steel);
        }
    }
    const int32_t hx = 124, hy = 32, wx = 240 - (int32_t)WINDING_HOUSE.w, wy = SC_GROUND - (int32_t)WINDING_HOUSE.h;
    sc_sprite(&HEADFRAME, hx, hy, n, 0, now);
    sc_wheel((float)hx + 20.0f, (float)hy + 15.0f, 7.0f, sc_turn, red);
    sc_wheel((float)hx + 27.0f, (float)hy + 39.0f, 7.0f, -sc_turn * 1.25f, red);
    sc_line((float)hx + 26.0f, (float)hy + 10.0f, (float)wx + 8.0f, (float)wy + 11.0f, steel);   /* the ropes, into
                                                                                         * the house's gable */
    sc_line((float)hx + 36.0f, (float)hy + 34.0f, (float)wx + 9.0f, (float)wy + 12.0f, steel);
    sc_sprite(&WINDING_HOUSE, wx, wy, n, 1, now);
}

/* a terricon: a cone of straight slopes to a narrow rounded top, its foot base, half hw wide, h high; its rocks in
 * stripes down it (each its colour), gullies between them dark, the top dark slate, lit from the left. Its track's
 * colour on its rim, and in its gullies as it sounds (glow); fog: far away, into the haze */
static const uint8_t SC_ROCK[7][3] = {{176, 88, 58}, {196, 119, 79}, {150, 82, 60}, {122, 112, 112},
                                      {92, 80, 86}, {168, 104, 72}, {74, 63, 69}};
/* a cone's half width on row y (0: none there): straight slopes to a narrow rounded top */
typedef struct {
    float cx, hw, h;
    int32_t base;
} sc_cone_t;
static inline float sc_half(const sc_cone_t *c, int32_t y)
{
    const float t = ((float)c->base - (float)y) / c->h, lin = c->hw * (0.88f * (1.0f - t) + 0.12f);
    if (t <= 0.9f)
        return t < 0.0f ? 0.0f : lin;
    const float tc = (t - 0.9f) / 0.1f;
    return tc >= 1.0f ? 0.0f : lin * fm_sqrtf(1.0f - tc * tc);
}

/* (1.7) the n_over cones after this one in its list are drawn over it: what they hide is not worked out (half of all the
 * pixels; the heaps were two thirds of HOME's frame, and a frame 200 to 450 ms under a full pattern). All that is the same
 * along a row or a stripe is worked out once there: a pixel's colour is its rock x a shade + a constant */
static void sc_terricon(const sc_cone_t *self, uint32_t n_over, uint16_t col565, uint32_t seed, float glow, float n,
                        float fog, int muted, int sel)
{
    const sc_cone_t *const over = self + 1;
    const float cx = self->cx, hw = self->hw, h = self->h;
    const int32_t base = self->base;
    const sc_rgb col = muted ? sc_c(110, 110, 118) : sc_from(col565);
    const sc_rgb haze = sc_mul(sc_mix(sc_c(188, 204, 216), sc_c(24, 36, 82), n), fog);
    const int32_t N = clamp((int32_t)(hw * 0.55f + 0.5f), 8, 53);
    const float rimw = sel ? 2.2f : 1.2f, hn = (float)N * 0.5f, clear = 1.0f - fog;
    const float lit = 1.08f + (0.72f * 0.86f - 1.08f) * n;   /* day .. night: how bright, and the night's blue over it */
    const sc_rgb blue = sc_mul(sc_c(40, 60, 120), 0.14f * n);
    if (muted)
        glow = 0.0f;
    const float rim = fm_minf(1.0f, 0.35f + 0.25f * n + 0.4f * glow);
    /* Rock colour depends on stripe and seed alone. Reuse it across
     * scanlines. The widest HOME cone spans 50 stripes plus wobble. */
    sc_rgb palette[56];
    for (int32_t k = -1; k <= N + 1; ++k) {
        const uint32_t hsh = ic_hash((uint32_t)(k + 64) * 977u + seed * 7919u);
        const uint8_t *a = SC_ROCK[hsh % 7u], *b = SC_ROCK[(hsh >> 8) % 7u];
        palette[k + 1] = sc_mix(sc_c(a[0], a[1], a[2]), sc_c(b[0], b[1], b[2]), 0.4f * (float)((hsh >> 16) & 255u) / 255.0f);
    }
    for (int32_t y = (int32_t)fm_floorf((float)base - h); y <= base; y++) {
        if (!sc_row(y))
            continue;
        const float ww = sc_half(self, y);
        if (ww < 0.6f)
            continue;
        const float t = ((float)base - (float)y) / h, du = 1.0f / ww;
        const float fade = fm_clampf((0.82f - t) / 0.25f, 0.0f, 1.0f), dark = fm_maxf(0.0f, (t - 0.7f) / 0.3f) * 0.85f;
        const float gully = 1.0f - 0.42f * fade, ridge = 1.0f + 0.22f * fade, edge = 1.0f - rimw * du;
        const float gl = glow > 0.0f ? fm_minf(1.0f, glow * (0.35f + 0.45f * t) * fade + glow * 0.2f) : 0.0f;
        const float amp = 0.9f * (1.0f - t), ang = (t * 11.0f + (float)seed) * (256.0f / 6.2831853f) + 0.5f;
        const int32_t x1 = clamp((int32_t)(cx + ww) + 2, 0, (int32_t)cv_w);
        int32_t lo[SEQ_TRACKS], hi[SEQ_TRACKS], last_k = -1000000, last_kk = -1000000;
        uint32_t covers = 0;
        for (uint32_t c = 0; c < n_over; c++) {   /* (a pixel less at each side: sure to be painted over) */
            const float w = sc_half(over + c, y);
            if (w < 3.0f || y > over[c].base)
                continue;
            lo[covers] = (int32_t)(over[c].cx - w + 1000.0f) - 1000 + 2;
            hi[covers++] = (int32_t)(over[c].cx + w + 1000.0f) - 1000 - 2;
        }
        float stripe = 0.0f;                 /* where the stripes start on this row (the gullies' wobble: a sine a stripe) */
        sc_rgb rock = palette[0];
        for (int32_t x = clamp((int32_t)fm_floorf(cx - ww), 0, (int32_t)cv_w); x < x1;) {
            int32_t end = x1;                /* the run seen from here: to the next cone in front */
            for (uint32_t c = 0; c < covers; c++)
                if (x >= lo[c] && x <= hi[c]) {
                    x = hi[c] + 1;
                    end = 0;
                } else if (lo[c] > x && lo[c] < end)
                    end = lo[c];
            if (!end)
                continue;
            float u = ((float)x + 0.5f - cx) * du;
            for (; x < end; x++, u += du) {
                if (u < -1.0f)
                    continue;
                if (u > 1.0f)
                    break;
                const float at = u * hn;
                const int32_t k = (int32_t)(at + hn);
                if (k != last_k) {
                    last_k = k;
                    stripe = hn + amp * LAKE_SIN((uint32_t)(int32_t)(ang + (float)k * (1.7f * 256.0f / 6.2831853f)) & 255u);
                }
                const float s = at + stripe;
                const int32_t kk = (int32_t)(s + 1.0f) - 1;   /* (s over -1: the wobble is under a stripe) */
                const float f = s - (float)kk;
                if (kk != last_kk) {
                    last_kk = kk;
                    rock = palette[clamp(kk + 1, 0, N + 2)];
                    if (dark > 0.0f)
                        rock = sc_mix(rock, sc_c(70, 62, 70), dark);
                }
                float shade = (0.78f - 0.38f * u) * lit;
                if (f < 0.3f)
                    shade *= gully;
                else if (f < 0.45f && u < 0.4f)
                    shade *= ridge;
                sc_rgb p = sc_c(rock.r * shade + blue.r, rock.g * shade + blue.g, rock.b * shade + blue.b);
                if (muted) {                 /* silent: grey */
                    const float l = (p.r * 0.299f + p.g * 0.587f + p.b * 0.114f) * 0.8f;
                    p = sc_mix(p, sc_c(l, l, l), 0.8f);
                }
                if (gl > 0.0f && f < 0.3f)
                    p = sc_mix(p, col, gl);
                if (u > edge || u < -edge)
                    p = sc_mix(p, col, rim);
                if (fog > 0.0f)
                    p = sc_c(p.r * clear + haze.r, p.g * clear + haze.g, p.b * clear + haze.b);
                const int32_t r = (int32_t)p.r, g = (int32_t)p.g, b = (int32_t)p.b;   /* (none below 0) */
                sc_set(x, y, RGB(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b));
            }
            if (x < end)
                break;                       /* (past its right edge) */
        }
    }
}

static float sc_amp(uint32_t t, uint32_t now)   /* a track's level (a drum's hit swelling it a moment), 0..1 */
{
    if (seq.mute >> t & 1u)
        return 0.0f;
    const uint32_t since = now - ui.hit_at[t];
    float a = ui.level[t];
    if (track_look(*track_engine(t)) <= LOOK_HAT && since < 400u)
        a += 0.6f * fm_expf(-(float)since / 90.0f);
    return fm_minf(a, 1.0f);
}

/* the terricons' places, as HOME has them: the drums' (D1..D4) in the back row, the synths' (S1..S4) in front; each
 * its own height, a little (not twins) */
static const uint8_t SC_BX[4] = {44, 104, 164, 224}, SC_FX[4] = {22, 84, 148, 212};
static const int8_t SC_VAR[SEQ_TRACKS] = {2, -3, 5, 0, 3, -2, 4, 0};

/* Back to front within each row, matching the original resting silhouette.
 * Animated height must never swap two overlapping slopes. */
static const uint8_t SC_ORDER[2][4] = {{6, 4, 7, 5}, {2, 0, 3, 1}};

/* The audio meter already follows the decay. Ease the visible rise over a few
 * frames and keep a single set of heights for both strips of HOME. */
static float sc_level[SEQ_TRACKS];
static void sc_motion(uint32_t now)
{
    static uint32_t last;
    const uint32_t elapsed = now - last;
    last = now;
    const float dt = (float)(elapsed > 48u ? 48u : elapsed);
    const float rise = 1.0f - fm_expf(-dt / 58.0f);
    const float fall = 1.0f - fm_expf(-dt / 42.0f);
    for (uint32_t t = 0; t < SEQ_TRACKS; t++) {
        const float target = sc_amp(t, now);
        const float delta = target - sc_level[t];
        if (elapsed > 250u || (delta > -0.002f && delta < 0.002f))
            sc_level[t] = target;
        else
            sc_level[t] += delta * (delta > 0.0f ? rise : fall);
    }
}

static uint32_t scene_us;                    /* the last frame's scene, both its canvases: DEBUG's HOME */
static void sc_heaps(const float *hgt, float foot, int32_t back, int32_t front, float n)   /* the tracks' terricons, each
                                              * hgt high: the drums' on row back, the synths' in front of them */
{
    sc_cone_t cone[SEQ_TRACKS];
    uint8_t of[SEQ_TRACKS];
    uint32_t cones = 0;
    for (uint32_t i = 0; i < SEQ_TRACKS; i++) {
        const uint32_t t = SC_ORDER[i / 4u][i % 4u];
        if (!track_used(t))
            continue;
        of[cones] = (uint8_t)t;
        cone[cones].cx = t < 4u ? SC_FX[t] : SC_BX[t - 4u];
        cone[cones].hw = hgt[t] * (t < 4u ? 1.1f : 1.15f) + foot;
        cone[cones].h = hgt[t];
        cone[cones++].base = t < 4u ? front : back;
    }
    for (uint32_t c = 0; c < cones; c++) {
        const uint32_t t = of[c];
        link_yield();                        /* (1.6: Link's packets meanwhile; 1.7: PLAY and the keys) */
        sc_terricon(cone + c, cones - 1u - c, TRACK_HUE[t], 11u + t, sc_level[t], n, t < 4u ? 0.0f : 0.32f,
                    seq.mute >> t & 1u, t == track_sel);
    }
}

static void sc_turn_follow(uint32_t now)   /* the sheaves on, once a frame: an eighth of a turn a beat, playing */
{
    static uint32_t turn_at;
    if (seq.playing && turn_at && now - turn_at < 1000u)
        sc_turn += (float)(now - turn_at) * 0.001f * (float)seq_bpm(&seq) / 60.0f * 0.7853982f;
    turn_at = now;
}

static void scene_home(int32_t dy, uint32_t now)
{
    static uint32_t took;
    const uint32_t t0 = plat_ticks24();
    sc_dy = dy;
    const float n = set.sky == SKY_DAY ? 0.0f : 1.0f;
    if (dy == 0)                             /* (once a frame: its first canvas) */
        sc_turn_follow(now);
    /* The lower canvas starts at row 144, below all skyline artwork. */
    if (dy == 0) {
        draw_sky(SC_GROUND + 1, 0, now);
        if (n > 0.0f)
            sc_ribbon(now, 48.0f, 18.0f, 1.0f);
        link_yield();                        /* (1.6: Link's packets meanwhile) */
        sc_works(n, now);
        link_yield();
    }
    {                                        /* the horizon, flaring at each kick; the plain */
        const float kick = sky_flare(LOOK_KICK, now, 120.0f);
        const uint16_t hz = n > 0.0f ? RGB(255, 46, 147) : RGB(255, 200, 150);
        for (int32_t y = SC_GROUND + 1; y < SC_FRONT; y++)   /* (the works' feet under it) */
            if (sc_row(y)) {
                const float t = (float)(y - SC_GROUND) / 50.0f;
                const uint16_t g = n > 0.0f ? RGB(6, 11, 30) : sc_565(sc_mix(sc_c(70, 84, 56), sc_c(40, 46, 36), t));
                cv_rect(0, y + dy, 240, 1, g);
            }
        for (int32_t x = 0; x < 240; x++)
            sc_blend(x, SC_GROUND, hz, (0.35f + 0.55f * kick) * (n * 0.9f + 0.1f));
    }
    /* the terricons: the drums' behind (smaller, in the haze), the synths' in front; fixed depth within each row.
     * Big at rest (user 2026-12-18: as the mock-up's, its levels hitting 1 at each note), growing as they sound. A
     * track with no step on in its pattern has none */
    const uint8_t *BX = SC_BX, *FX = SC_FX;
    const int8_t *VAR = SC_VAR;
    if (dy == 0) sc_motion(now);
    float hgt[SEQ_TRACKS];
    const float *amp = sc_level;
    for (uint32_t t = 0; t < SEQ_TRACKS; t++) {
        hgt[t] = (t < 4u ? 50.0f + 22.0f * fm_minf(1.0f, amp[t] * 1.3f) : 28.0f + 16.0f * fm_minf(1.0f, amp[t] * 1.3f)) +
                 (float)VAR[t];
    }
    sc_heaps(hgt, 6.0f, SC_BACK, SC_FRONT, n);
    if (track_used(track_sel)) {             /* the selected track's: over its peak a marker, its name */
        const int32_t tx = track_sel < 4u ? FX[track_sel] : BX[track_sel - 4u];
        const int32_t ty = (track_sel < 4u ? SC_FRONT : SC_BACK) - (int32_t)hgt[track_sel] + dy;
        for (int32_t k = 0; k < 6; k++)      /* (a shadow under it first: readable over a cloud) */
            cv_rect(tx - k + 1, ty - 4 - k, 2 * k + 1, 1, C_BLACK);
        for (int32_t k = 0; k < 6; k++)
            cv_rect(tx - k, ty - 5 - k, 2 * k + 1, 1, C_WHITE);
        cv_text(tx - text_w(&FONT_T, TRACK_NAME[track_sel]) / 2 + 1, ty - 23, &FONT_T, TRACK_NAME[track_sel], C_BLACK);
        cv_text(tx - text_w(&FONT_T, TRACK_NAME[track_sel]) / 2, ty - 24, &FONT_T, TRACK_NAME[track_sel], C_WHITE);
    }
    took = (dy == 0 ? 0u : took) + (plat_ticks24() - t0) / PLAT_TICKS_PER_US;
    if (dy != 0)
        scene_us = took;
}

/* the mine far off, in the haze, on the horizon hz (the scene's row; base: the drawing's, sky_at's): the
 * chimney at chx; HOME's headframe, half its size, its left at x0 (each pixel four of its own, their colours averaged;
 * one of four a half-tone), its two red sheaves turning as HOME's. The effect's pond's, the show's */
static void sc_far_mine(int32_t hz, int32_t chx, int32_t x0, int32_t base, float n)
{
    const int32_t dy = base - hz;
    {
        const sc_rgb haze = sc_from(sky_at(hz - 20 + dy, base));
        const sc_rgb ink = n > 0.0f ? sc_c(30, 42, 80) : sc_c(112, 124, 140);
        const uint16_t c = sc_565(sc_mix(ink, haze, 0.3f));
        for (int32_t y = hz - 26; y < hz; y++)   /* (the chimney, tapering) */
            if (sc_row(y))
                cv_rect(chx - (y - hz + 26 > 15 ? 1 : 0), y + dy, y - hz + 26 > 15 ? 3 : 2, 1, c);
        const scene_sprite_t *s = &HEADFRAME;
        const int32_t w = (int32_t)s->w / 2, h = (int32_t)s->h / 2, y0 = hz + 1 - h;
        sc_rgb col[16];
        for (uint32_t k = 1; k < 16u; k++) {
            const sc_rgb p = sc_from(s->pal[k]);
            col[k] = sc_mix(sc_mix(p, sc_mix(sc_night(p), SC_MOON, 0.3f), n), haze, 0.18f);   /* (by night moonlit:
                                                                                          * seen across the plain) */
        }
        for (int32_t y = 0; y < h; y++) {
            if (!sc_row(y0 + y))
                continue;
            for (int32_t x = 0; x < w; x++) {
                sc_rgb sum = sc_c(0, 0, 0);
                uint32_t m = 0;
                for (uint32_t q = 0; q < 4u; q++) {
                    const uint32_t i = sc_px(s, 2 * x + (int32_t)(q & 1u), 2 * y + (int32_t)(q >> 1));
                    if (i) {
                        sum = sc_c(sum.r + col[i].r, sum.g + col[i].g, sum.b + col[i].b);
                        m++;
                    }
                }
                if (!m)
                    continue;
                const sc_rgb a = sc_mul(sum, 1.0f / (float)m);
                if (m >= 2u)
                    sc_set(x0 + x, y0 + y, sc_565(a));
                else
                    sc_blend(x0 + x, y0 + y, sc_565(a), 0.5f);
            }
        }
        const uint16_t red = sc_565(sc_mix(sc_mix(sc_c(196, 52, 40), sc_night(sc_c(196, 52, 40)), n), haze, 0.15f));
        static const float WH[2][3] = {{10.0f, 7.5f, 1.0f}, {13.5f, 19.5f, -1.25f}};   /* (HOME's, halved; how fast) */
        for (uint32_t k = 0; k < 2u; k++) {  /* a sheave: its rim, four spokes */
            const float cx = (float)x0 + WH[k][0], cy = (float)y0 + WH[k][1], an = sc_turn * WH[k][2];
            for (int32_t y = (int32_t)cy - 5; y <= (int32_t)cy + 5; y++)
                for (int32_t x = (int32_t)cx - 5; x <= (int32_t)cx + 5; x++) {
                    const float dx = (float)x + 0.5f - cx, dy2 = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy2 * dy2);
                    if (fm_fabsf(d - 3.6f) <= 0.6f && sc_row(y))
                        sc_set(x, y, red);
                }
            for (uint32_t q = 0; q < 2u; q++) {
                const float a = an + (float)q * 1.5707963f, ex = fm_cosf(a) * 3.0f, ey = fm_sinf(a) * 3.0f;
                sc_line(cx - ex, cy - ey, cx + ex, cy + ey, red);
            }
        }
    }
}

/* the sky over a page's scene, from row top to the horizon hz (base: its drawing row); its moon, or by day its sun, at
 * (lx, ly) */
static void sc_sky(int32_t top, int32_t hz, int32_t lx, int32_t ly, int32_t base, uint32_t now)
{
    const int32_t dy = base - hz;
    const float time = (float)(now % 600000u) * 0.001f;
    for (int32_t y = top; y < hz; y++)
        if (sc_row(y))
            cv_rect(0, y + dy, 240, 1, sky_at(y + dy, base));
    if (set.sky != SKY_DAY) {                /* the stars, twinkling, the brighter flashing at each hi-hat; the moon */
        const float hat = sky_flare(LOOK_HAT, now, 90.0f);
        for (uint32_t i = 0; i < 26u; i++) {
            const uint32_t h = ic_hash(i * 977u + 31u);
            const int32_t x = (int32_t)(h % 240u), y = top + 3 + (int32_t)((h >> 8) % (uint32_t)(hz - top - 12));
            const int bright = i % 5u == 0u;
            const float tw = fm_clampf(0.5f + 0.35f * fm_sinf(time * 2.6f + (float)i * 1.9f) + (bright ? hat * 0.8f : 0.0f),
                                       0.0f, 1.0f);
            const uint16_t sky = sky_at(y + dy, base), star = i % 7u == 3u ? RGB(200, 220, 255) : RGB(255, 255, 240);
            if (bright) {
                const uint16_t d = mix565(sky, star, (int32_t)(100.0f * tw));
                cv_rect(x - 1, y + dy, 3, 1, d);
                cv_rect(x, y - 1 + dy, 1, 3, d);
            }
            cv_rect(x, y + dy, 1, 1, mix565(sky, star, (int32_t)(256.0f * tw * (bright ? 1.0f : 0.75f))));
        }
        draw_moon(lx, ly + dy, base, time);
    } else {                                 /* the sun, flaring at each kick; two clouds drifting at the tempo's pace */
        const float kick = sky_flare(LOOK_KICK, now, 120.0f), speed = 3.0f * (float)seq_bpm(&seq) / 60.0f;
        sky_light(lx, ly - 3 + dy, 8.0f + 1.5f * kick, 12.0f, RGB(255, 226, 110), RGB(255, 220, 90),
                  0.45f + 0.4f * kick, base, 0, 0, 0.0f);
        for (uint32_t c = 0; c < 2u; c++) {
            const float sc = c ? 0.42f : 0.55f;
            float pos = (c ? 150.0f : 20.0f) + time * speed * sc;
            pos -= fm_floorf(pos / 300.0f) * 300.0f;
            draw_cloud(pos - 40.0f, (float)(top + 17 + 8 * (int32_t)c + dy), sc, base, c);
        }
    }
}

static void sc_horizon(int32_t hz, float n, uint32_t now, float more)   /* the horizon, flaring at each kick */
{
    const float a = (0.3f + 0.55f * sky_flare(LOOK_KICK, now, 120.0f) + more) * (n * 0.9f + 0.1f);
    const uint16_t glow = n > 0.0f ? RGB(255, 46, 147) : RGB(255, 200, 150);
    if (sc_row(hz))
        for (int32_t x = 0; x < 240; x++)
            sc_blend(x, hz, glow, a);
}

/* the effect's pages (HALL, TAPE, ECHO): HOME's town across a pond, by night or by day as SKY has it. The sky
 * from the page's row top down to the horizon, its stars and moon (by day the sun and two clouds); on the horizon,
 * far off in the haze, the mine (a chimney, a headframe); the far bank under it, the drums' terricons on it, the
 * synths' in front on the shore, as HOME's, smaller, in their places, each growing as its track sounds, the tallest of
 * a row first. All of it mirrored in the water down to the row foot: darker the deeper, every other row darker still
 * (the water's lines), each row swayed sideways a little, and by sway px more (MOD, while the water moves); the
 * horizon flaring at each kick. The rings on the water: draw_lake. dy: the drawing's row less the page's */
#define SL_BANK 7                            /* the far bank's rows, from the horizon to the water */
static void scene_lake(int32_t top, int32_t shore, int32_t foot, int32_t dy, uint32_t now, float sway)
{
    sc_dy = dy;
    const float n = set.sky == SKY_DAY ? 0.0f : 1.0f, time = (float)(now % 600000u) * 0.001f;
    const int32_t hz = shore - SL_BANK, base = hz + dy;   /* (the horizon's drawing row: sky_at's, the moon's, the
                                                           * clouds') */
    sc_sky(top, hz, 198, top + 24, base, now);
    sc_turn_follow(now);
    link_yield();                            /* (1.6: Link's packets meanwhile) */
    sc_far_mine(hz, 54, 138, base, n);
    link_yield();
    sc_motion(now);
    for (int32_t y = hz; y < shore; y++)     /* the far bank */
        if (sc_row(y)) {
            const float t = (float)(y - hz) / (float)SL_BANK;
            cv_rect(0, y + dy, 240, 1, n > 0.0f ? sc_565(sc_mix(sc_c(10, 16, 38), sc_c(6, 9, 22), t))
                                                : sc_565(sc_mix(sc_c(92, 104, 74), sc_c(64, 74, 54), t)));
        }
    float hgt[SEQ_TRACKS];
    const float *amp = sc_level;
    for (uint32_t t = 0; t < SEQ_TRACKS; t++) {
        hgt[t] = (t < 4u ? 0.68f * (50.0f + 22.0f * fm_minf(1.0f, amp[t] * 1.3f))   /* (HOME's, two thirds and more) */
                         : 0.72f * (28.0f + 16.0f * fm_minf(1.0f, amp[t] * 1.3f))) + 0.6f * (float)SC_VAR[t];
    }
    sc_heaps(hgt, 4.0f, hz + 3, shore, n);
    sc_horizon(hz, n, now, 0.0f);
    {                                        /* the water: all of it mirrored */
        const uint16_t water = n > 0.0f ? RGB(3, 7, 20) : RGB(50, 82, 118);
        for (int32_t y = shore; y < foot; y++) {
            link_yield();
            if (!sc_row(y))
                continue;
            const int32_t k = y - shore + 1, src = shore - k;
            if (src < top)
                break;
            const float depth = (float)k / (float)(foot - shore);
            const float wob = sway * fm_sinf(time * 5.0f + (float)y * 0.9f) +
                              (0.5f + 1.5f * depth) * fm_sinf(time * 1.3f + (float)y * 1.7f);
            const int32_t ox = (int32_t)fm_floorf(wob + 0.5f);
            const int32_t a = (int32_t)(256.0f * ((n > 0.0f ? 0.36f : 0.3f) + 0.3f * depth + (k & 1 ? 0.1f : 0.0f)));
            for (int32_t x = 0; x < 240; x++) {
                const int32_t sx = x + ox < 0 ? 0 : x + ox > 239 ? 239 : x + ox;
                sc_set(x, y, mix565(cv_get(sx, src + dy), water, a));
            }
        }
    }
}

/* LIVE's (1.14): HOME's town again, from the mine's railway: the headframe and the chimney far off, the tracks'
 * terricons (a muted one's grey), and in front of them the line, a sleeper a sixteenth of two bars, with an ore cart on
 * it at x (in pixels). fire: 0..1, an effect held: the coal glows and the horizon with it; none, HOME's ribbon */
#define SV_HZ 51
#define SV_SHORE 62                          /* the terricons' feet */
#define SV_RAIL 73
#define SV_FOOT 76                           /* the scene's end */
static void scene_live(uint32_t now, float cart, float fire)
{
    sc_dy = 0;                               /* (at the top of its canvas, whole) */
    const float n = set.sky == SKY_DAY ? 0.0f : 1.0f, time = (float)(now % 600000u) * 0.001f;
    const int32_t hz = SV_HZ;
    sc_sky(0, hz, 214, 19, hz, now);
    if (n > 0.0f && fire == 0.0f)
        sc_ribbon(now, 20.0f, 9.0f, 0.667f);
    sc_turn_follow(now);
    link_yield();
    sc_far_mine(hz, 186, 9, hz, n);
    link_yield();
    sc_motion(now);
    for (int32_t y = hz; y < SV_RAIL - 6; y++) {   /* the plain */
        const float t = fm_minf((float)(y - hz) / 20.0f, 1.0f);
        cv_rect(0, y, 240, 1, sc_565(n > 0.0f ? sc_mix(sc_c(12, 18, 42), sc_c(6, 9, 22), t)
                                              : sc_mix(sc_c(92, 104, 74), sc_c(56, 64, 48), t)));
    }
    sc_horizon(hz, n, now, 0.4f * fire);
    float hgt[SEQ_TRACKS];
    for (uint32_t t = 0; t < SEQ_TRACKS; t++) {
        const float a = fm_minf(1.0f, sc_level[t] * 1.3f);
        hgt[t] = (t < 4u ? 0.62f * (50.0f + 22.0f * a) : 0.66f * (28.0f + 16.0f * a)) + 0.55f * (float)SC_VAR[t];
    }
    sc_heaps(hgt, 4.0f, hz + 4, SV_SHORE + 3, n);
    link_yield();
    /* the line: its ballast, the sleepers' ends, a rail lit along its head */
    for (int32_t y = SV_RAIL - 8; y < SV_FOOT; y++)
        for (int32_t x = 0; x < 240; x++) {
            const uint32_t h = ic_hash((uint32_t)(x / 2) * 131u + (uint32_t)y * 977u);
            const float down = (float)(y - (SV_RAIL - 8));
            if (down < (float)(ic_hash((uint32_t)(x / 3) * 71u) & 3u) * 0.7f)   /* (its edge, uneven) */
                continue;
            const sc_rgb p = sc_mul(sc_mix(sc_c(96, 84, 82), sc_c(46, 40, 44), down * 0.1f), 0.55f + (float)(h & 255u) * 0.00275f);
            sc_set(x, y, sc_565(n > 0.0f ? sc_night(p) : p));
        }
    for (int32_t x = 2; x < 240; x += 7) {
        const sc_rgb w = n > 0.0f ? sc_night(sc_c(122, 78, 50)) : sc_c(122, 78, 50);
        cv_rect(x + 2, SV_RAIL, 4, 1, sc_565(sc_mul(w, 1.1f)));
        cv_rect(x + 2, SV_RAIL + 1, 4, 2, sc_565(sc_mul(w, 0.8f)));
    }
    cv_rect(0, SV_RAIL - 2, 240, 1, n > 0.0f ? RGB(168, 182, 210) : RGB(210, 212, 216));
    cv_rect(0, SV_RAIL - 1, 240, 1, n > 0.0f ? RGB(58, 64, 88) : RGB(92, 94, 104));
    /* the cart: its shadow, its wheels on the rail, the tub over them; near, so less of the night on it */
    const int32_t cx = (int32_t)(cart + 0.5f), x0 = cx - (int32_t)CART.w / 2, y0 = SV_RAIL - 6 - (int32_t)CART.h;
    for (int32_t k = 0; k < 2; k++)
        for (int32_t x = k - 21; x <= 25; x++)
            sc_blend(cx + x, SV_RAIL - 4 + k, C_BLACK, 0.42f);
    const float an = cart / 4.6f, co = fm_cosf(an), si = fm_sinf(an);   /* (the wheels roll as far as it goes) */
    for (int32_t s = -12; s <= 12; s += 24)
        for (int32_t y = -5; y <= 5; y++)
            for (int32_t x = -5; x <= 5; x++) {
                const float px = (float)x, py = (float)y, d = fm_sqrtf(px * px + py * py), lit = 0.75f - (px + py) * 0.07f;
                if (d > 5.0f)
                    continue;
                const int spoke = fm_fabsf(px * co + py * si) < 0.6f || fm_fabsf(py * co - px * si) < 0.6f;
                const sc_rgb c = d > 3.5f ? sc_mul(sc_c(214, 222, 240), lit) : d < 1.3f ? sc_c(255, 214, 130) :
                                 spoke ? sc_mul(sc_c(188, 194, 214), lit) : sc_c(26, 26, 34);
                sc_set(cx + s + x, SV_RAIL - 7 + y, sc_565(sc_mix(c, sc_night(c), n * 0.3f)));
            }
    for (int32_t y = 0; y < (int32_t)CART.h; y++)
        for (int32_t x = 0; x < (int32_t)CART.w; x++) {
            const uint32_t i = sc_px(&CART, x, y);
            if (!i)
                continue;
            sc_rgb p = sc_from(CART.pal[i]);
            p = sc_mix(p, sc_night(p), n * 0.35f);
            if (n > 0.0f && (!sc_px(&CART, x, y - 1) || (x > 25 && !sc_px(&CART, x + 1, y))))
                p = sc_mix(p, SC_MOON, 0.42f);
            if (fire > 0.0f && y < 14) {     /* embers in the coal */
                const uint32_t h = ic_hash((uint32_t)(x / 2) * 379u + (uint32_t)(y / 2) * 7919u);
                const float e = fm_sinf(time * (3.0f + (float)(h & 3u)) + (float)(h & 63u)) * 0.5f + 0.35f;
                p = (h >> 7) % 5u < 2u ? sc_mix(p, sc_c(255, 120, 34), fire * fm_maxf(e, 0.0f))
                                       : sc_mix(p, sc_c(150, 52, 20), fire * 0.28f);
            }
            sc_set(x0 + x, y0 + y, sc_565(p));
        }
}
