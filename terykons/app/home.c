/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* HOME's look: each track's colour and level, the sky (the sun's flare, the moon, the clouds).
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* HOME: the terricons (0.28; 0.27's rings before). A ridge of eight, S1 at the left to D4 at the right, on one
 * ground line; each its height and place, the overlapping ones drawn from the tallest (furthest) to the lowest. Spoil
 * heaps as the Donbas has them: their tops flat, a terrace on each slope, gullies down them */
#define HOME_FOOT 28                         /* HOME's scene goes on under the page, 28 rows more (two canvases:
                                              * 144 rows at most each); its band, 32 high, under it */
#define HOME_BAND_Y (180 + HOME_FOOT)
#define TC_N 22                              /* points up each slope (2 TC_N + 1 along it) */
static const uint16_t TRACK_HUE[SEQ_TRACKS] = {   /* each track's colour, left to right: rose to violet */
    RGB(255, 61, 127), RGB(255, 106, 61), RGB(255, 166, 43), RGB(255, 225, 74),
    RGB(75, 227, 122), RGB(30, 196, 170), RGB(61, 155, 255), RGB(155, 107, 255)};

/* how a terricon moves, by its engine: up to three waves along its slopes (how many half waves from foot to foot,
 * their share, how fast they travel, in radians a second), how far they bend at full level (px, the tallest's) and
 * how fast its level falls (ms) */
enum { LOOK_KICK, LOOK_SNARE, LOOK_HAT, LOOK_BASS, LOOK_LEAD, LOOK_PAD, LOOK_PLUCK, LOOK_TEXTURE };
static const struct { uint8_t k[3]; float w[3], speed[3], depth, release; } TRACK_LOOK[] = {
    {{3, 5, 0}, {1.0f, 0.5f, 0.0f}, {4.0f, 7.0f, 0.0f}, 6.0f, 140.0f},      /* a kick: a strong bulge, quick */
    {{7, 11, 0}, {0.8f, 0.6f, 0.0f}, {6.0f, 9.0f, 0.0f}, 4.5f, 160.0f},     /* a snare */
    {{13, 19, 23}, {0.6f, 0.5f, 0.4f}, {9.0f, 13.0f, 17.0f}, 3.0f, 90.0f},  /* a hi-hat: small quick teeth */
    {{2, 3, 0}, {1.0f, 0.6f, 0.0f}, {1.5f, 2.0f, 0.0f}, 5.0f, 260.0f},      /* a bass: big, smooth */
    {{3, 5, 0}, {0.8f, 0.5f, 0.0f}, {2.0f, 3.0f, 0.0f}, 4.0f, 200.0f},      /* a lead */
    {{2, 3, 0}, {0.8f, 0.5f, 0.0f}, {0.4f, 0.6f, 0.0f}, 4.0f, 500.0f},      /* a pad: slow waves */
    {{4, 6, 0}, {0.7f, 0.5f, 0.0f}, {3.0f, 4.0f, 0.0f}, 4.0f, 180.0f},      /* a pluck */
    {{9, 14, 0}, {0.6f, 0.5f, 0.0f}, {5.0f, 8.0f, 0.0f}, 3.0f, 130.0f}};    /* noise, grains, words */

static uint32_t track_look(uint32_t engine)
{
    switch (engine) {
    case GRAV_ENGINE_BASS_DRUM: case GRAV_ENGINE_SYN_KICK: return LOOK_KICK;
    case GRAV_ENGINE_SNARE_DRUM: case GRAV_ENGINE_SYN_SNARE: return LOOK_SNARE;
    case GRAV_ENGINE_HI_HAT: case GRAV_ENGINE_RING_HAT: return LOOK_HAT;
    case GRAV_ENGINE_VA_VCF: case GRAV_ENGINE_FM: case GRAV_ENGINE_VIRTUAL_ANALOG: return LOOK_BASS;
    case GRAV_ENGINE_CHORDS: case GRAV_ENGINE_STRING_MACHINE: case GRAV_ENGINE_SWARM: case GRAV_ENGINE_ADDITIVE:
    case GRAV_ENGINE_WAVE_TERRAIN: return LOOK_PAD;
    case GRAV_ENGINE_STRING: case GRAV_ENGINE_MODAL: case GRAV_ENGINE_PARTICLE: return LOOK_PLUCK;
    case GRAV_ENGINE_NOISE: case GRAV_ENGINE_GRAIN: case GRAV_ENGINE_SPEECH: return LOOK_TEXTURE;
    default: return LOOK_LEAD;
    }
}

static int track_used(uint32_t t)            /* a step on in its pattern: it has a terricon */
{
    const seq_track_t *tr = &seq.pat.track[t];
    for (uint32_t i = 0; i < tr->length && i < SEQ_STEPS; i++)
        if (tr->step[i].on)
            return 1;
    return 0;
}

/* each track's level: the render's measure of it (grav_track_peak, every block), up at once, falling back as its
 * look says; a silent track's none. 1 while any moves (or a drum's hit still swells) */
static int levels_update(uint32_t now)
{
    const uint32_t dt = now - ui.level_at;
    int moving = 0;
    ui.level_at = now;
    for (uint32_t t = 0; t < SEQ_TRACKS; t++) {
        const float p = grav_track_peak[t], v = p > 0.0f ? p / (p + 0.12f) : 0.0f;
        float e = ui.level[t] * fm_expf(-(float)dt / TRACK_LOOK[track_look(*track_engine(t))].release);
        if (v > e)
            e = v;
        if (seq.mute >> t & 1u || e < 0.004f)
            e = 0.0f;
        moving |= e != ui.level[t] || e > 0.0f || now - ui.hit_at[t] < 200u;
        ui.level[t] = e;
        ui.level_heard |= (uint8_t)((e > 0.02f) << t);
    }
    return moving;
}

/* a line through n points, w pixels thick: cv_line's pixels along it, a w x w square on each, a run of them along a
 * row or a column filled as one rectangle (the pixels of w x w one-pixel lines, for a fraction of the work) */
static void thick_line(const int16_t *x, const int16_t *y, uint32_t n, uint16_t c, int32_t w)
{
    const int32_t o = (w - 1) / 2;
    for (uint32_t i = 0; i + 1u < n; i++) {
        int32_t x0 = x[i], y0 = y[i];
        const int32_t x1 = x[i + 1u], y1 = y[i + 1u];
        const int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
        const int32_t dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
        int32_t err = dx + dy, lx = x0, hx = x0, ly = y0, hy = y0;   /* the run so far: lx..hx, ly..hy */
        while (x0 != x1 || y0 != y1) {       /* (cv_line's steps) */
            const int32_t e2 = 2 * err;
            if (e2 >= dy) {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y0 += sy;
            }
            if ((y0 == ly && ly == hy) || (x0 == lx && lx == hx)) {   /* along the run's row or column */
                lx = x0 < lx ? x0 : lx;
                hx = x0 > hx ? x0 : hx;
                ly = y0 < ly ? y0 : ly;
                hy = y0 > hy ? y0 : hy;
            } else {
                cv_rect(lx - o, ly - o, hx - lx + w, hy - ly + w, c);
                lx = hx = x0;
                ly = hy = y0;
            }
        }
        cv_rect(lx - o, ly - o, hx - lx + w, hy - ly + w, c);
    }
}

/* the ground under a line through n points left to right, down to the base, in colour c (what is behind it hidden) */
static void ground_under(const int16_t *x, const int16_t *y, uint32_t n, int32_t base, uint16_t c)
{
    for (uint32_t i = 0; i + 1u < n; i++)
        for (int32_t col = x[i]; col < x[i + 1u]; col++) {
            const int32_t yy = y[i] + (y[i + 1u] - y[i]) * (col - x[i]) / (x[i + 1u] - x[i]);
            cv_rect(col, yy, 1, base - yy, c);
        }
}

static uint16_t sky_at(int32_t y, int32_t base)   /* the sky's colour on row y, the horizon at base (0.29.2..0.45: one
                                                   * colour) */
{
    /* as HOME's scene: by day blue above, a pale haze at the horizon; by night deep blue to a navy at it */
    const float t = fm_clampf(1.0f - (float)(base - y) / 124.0f, 0.0f, 1.0f);
    if (set.sky == SKY_DAY)
        return mix565(RGB(96, 150, 214), RGB(205, 220, 228), (int32_t)(256.0f * t * (0.6f + 0.4f * t)));
    return mix565(RGB(6, 11, 30), RGB(20, 34, 82), (int32_t)(256.0f * t));
}

static float sky_flare(uint32_t look, uint32_t now, float ms)   /* the last hit of a track of this look, fading */
{
    float f = 0.0f;
    for (uint32_t t = 0; t < SEQ_TRACKS; t++)
        if (track_look(*track_engine(t)) == look && !(seq.mute >> t & 1u) && now - ui.hit_at[t] < 600u)
            f = fm_maxf(f, fm_expf(-(float)(now - ui.hit_at[t]) / ms));
    return f;
}

/* a disc of light at (cx, cy): r its core in colour c, then its glow over the sky, fading out over g pixels (a: its
 * strength, 0..1); a moon's dark part: none of it where it is inside the disc (dx, dy) of radius rd */
static void sky_light(int32_t cx, int32_t cy, float r, float g, uint16_t c, uint16_t glow, float a, int32_t base,
                      int32_t dx, int32_t dy, float rd)
{
    const int32_t e = (int32_t)(r + g) + 1;
    for (int32_t y = cy - e; y <= cy + e; y++) {
        if (y < 0 || y >= base)
            continue;
        const uint16_t sky = sky_at(y, base);
        for (int32_t x = cx - e; x <= cx + e; x++) {
            const float fx = (float)(x - cx), fy = (float)(y - cy), d = fm_sqrtf(fx * fx + fy * fy);
            if (d > r + g)
                continue;
            if (d <= r) {
                const float ox = fx - (float)dx, oy = fy - (float)dy;
                if (rd <= 0.0f || ox * ox + oy * oy > rd * rd)
                    cv_rect(x, y, 1, 1, c);
                continue;
            }
            const float k = 1.0f - (d - r) / g;
            cv_rect(x, y, 1, 1, mix565(sky, glow, (int32_t)(256.0f * a * k * k)));
        }
    }
}

/* the moon, at the top right: a crescent, its light shimmering, its glow breathing, a ripple of light going
 * out from it now and again. A clean crescent: its glow by its lit edge alone, its dark part the sky */
static void draw_moon(int32_t cx, int32_t cy, int32_t base, float time)
{
    const float r = 12.0f, rc = 11.0f, g = 14.0f + 3.0f * fm_sinf(time * 0.6f);   /* (rc: the disc taken out of it, at
                                                                               * (6, -4) from its middle) */
    const float a = 0.22f + 0.08f * fm_sinf(time * 0.9f) + 0.05f * fm_sinf(time * 2.3f);
    float ring = time * 5.0f;
    ring -= fm_floorf(ring / 19.0f) * 19.0f;
    const uint16_t lit = mix565(RGB(225, 222, 190), RGB(255, 251, 230), (int32_t)(128.0f + 127.0f * fm_sinf(time * 1.3f)));
    const int32_t e = (int32_t)(r + g) + 2;
    for (int32_t y = cy - e; y <= cy + e; y++) {
        if (y < 0 || y >= base)
            continue;
        const uint16_t sky = sky_at(y, base);
        for (int32_t x = cx - e; x <= cx + e; x++) {
            const float fx = (float)(x - cx), fy = (float)(y - cy), ox = fx - 6.0f, oy = fy + 4.0f;
            const float d1 = fm_sqrtf(fx * fx + fy * fy), d2 = fm_sqrtf(ox * ox + oy * oy);
            if (d1 <= r) {                   /* the crescent, softer towards its dark side; its dark part the sky's */
                if (d2 > rc)
                    cv_rect(x, y, 1, 1, mix565(sky, lit, (int32_t)(256.0f * fm_minf(1.0f, (d2 - rc) * 0.7f + 0.35f))));
                continue;
            }
            if (d1 - r > g)
                continue;
            /* the glow: as lit as the disc's edge nearest it (none by its dark part) */
            const float qx = fx / d1 * r - 6.0f, qy = fy / d1 * r + 4.0f;
            const float lit_edge = fm_clampf((fm_sqrtf(qx * qx + qy * qy) - rc) * 0.25f + 0.3f, 0.0f, 1.0f);
            const float k = 1.0f - (d1 - r) / g, w = d1 - r - ring;
            const float glow = (a * k * k + 0.12f * fm_expf(-w * w / 3.0f) * (1.0f - ring / 19.0f)) * lit_edge;
            cv_rect(x, y, 1, 1, mix565(sky, RGB(230, 230, 205), (int32_t)(256.0f * fm_minf(1.0f, glow))));
        }
    }
}

/* (0.45: here, it was fm1-base's device/gfx.c before) c over what is on the canvas, each channel the brighter of the
 * two: light over light (a ring crossing a ring) adds up to the brighter, never darkens it */
static inline void cv_glow(int32_t x, int32_t y, uint16_t c)
{
    y += cv_oy;
    if ((uint32_t)x < cv_w && y >= cv_y0 && y < cv_y1) {
        uint16_t *p = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
        const uint32_t o = swap16(*p);
        const uint32_t r = (c & 0xF800u) > (o & 0xF800u) ? c & 0xF800u : o & 0xF800u;
        const uint32_t g = (c & 0x07E0u) > (o & 0x07E0u) ? c & 0x07E0u : o & 0x07E0u;
        const uint32_t b = (c & 0x001Fu) > (o & 0x001Fu) ? c & 0x001Fu : o & 0x001Fu;
        *p = swap16(r | g | b);
    }
}

/* the canvas's pixel at (x, y), or black off it (what a see-through thing is drawn over) */
static uint16_t cv_get(int32_t x, int32_t y)
{
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1)
        return C_BLACK;
    return swap16(cv_px[(uint32_t)y * cv_w + (uint32_t)x]);
}

/* a cloud, soft and see-through: eleven puffs of different sizes, each densest in its middle, thinning to its
 * edge; the sky shows through it (three quarters of it white at most), its top bright, its underside a little greyer
 * and bluer, as a lit cloud's. (x0, y0): its first puff's middle; sc its size; n its shape (each cloud its own) */
static void draw_cloud(float x0, float y0, float sc, int32_t base, uint32_t n)
{
    static const int8_t PUFF[11][3] = {{0, 2, 7}, {7, -4, 8}, {15, -8, 10}, {24, -9, 11}, {33, -5, 9}, {40, 0, 7},
                                       {6, 5, 7}, {15, 5, 8}, {25, 4, 8}, {34, 4, 7}, {20, -1, 10}};
    float cx[11], cy[11], r2[11];
    for (uint32_t k = 0; k < 11u; k++) {     /* (each cloud its puffs a little apart: its own shape) */
        const float r = (float)PUFF[k][2] * sc * (0.85f + 0.3f * ic_rnd(n * 31u + k));
        cx[k] = x0 + (float)PUFF[k][0] * sc;
        cy[k] = y0 + (float)PUFF[k][1] * sc;
        r2[k] = r * r;
    }
    const int32_t xa = (int32_t)(x0 - 10.0f * sc), xb = (int32_t)(x0 + 50.0f * sc);
    const int32_t ya = (int32_t)(y0 - 22.0f * sc), yb = (int32_t)(y0 + 13.0f * sc);
    for (int32_t y = ya; y <= yb; y++) {
        if (y < 0 || y >= base)
            continue;
        const float v = fm_clampf(((float)y - (y0 - 20.0f * sc)) / (32.0f * sc), 0.0f, 1.0f);   /* (0 its top, 1 its foot) */
        const uint16_t tint = mix565(RGB(250, 252, 255), RGB(176, 192, 222), (int32_t)(256.0f * v * v));
        for (int32_t x = xa; x <= xb; x++) {
            float dens = 0.0f;
            for (uint32_t k = 0; k < 11u; k++) {
                const float dx = (float)x - cx[k], dy = (float)y - cy[k], f = 1.0f - (dx * dx + dy * dy) / r2[k];
                if (f > dens)
                    dens = f;
            }
            if (dens <= 0.0f)
                continue;
            const float a = fm_minf(1.0f, dens * 2.2f) * 0.78f;   /* (soft at its edge, the sky through it) */
            cv_rect(x, y, 1, 1, mix565(cv_get(x, y), tint, (int32_t)(256.0f * a)));   /* (over what is there:
                                                                              * the sun shows through) */
        }
    }
}

static void draw_sky(int32_t base, int32_t dy, uint32_t now)
{
    for (int32_t y = 0; y < base; y++)
        cv_rect(0, y, 240, 1, sky_at(y, base));
    const float time = (float)(now % 600000u) * 0.001f;
    if (set.sky == SKY_DAY) {
        const float kick = sky_flare(LOOK_KICK, now, 120.0f);   /* the sun, flaring at each kick */
        sky_light(196, 26 + dy, 11.0f + 2.0f * kick, 15.0f, RGB(255, 226, 110), RGB(255, 220, 90), 0.45f + 0.4f * kick, base,
                  0, 0, 0.0f);
        static const uint8_t AT[3] = {0, 90, 170}, Y[3] = {36, 50, 28}, SCALE[3] = {100, 80, 70};   /* (low in the
                                                                                   * sky, over the heaps' tops) */
        const float speed = 3.0f * (float)seq_bpm(&seq) / 60.0f;   /* the clouds: slowly, at the tempo's pace */
        /* (0.63) each cloud's way summed as it goes. Its place was the time x the speed: every cloud leapt as TEMPO
         * was turned (ten minutes in, 30 px a BPM), and two of the three when the time went round */
        static float way[3];
        static uint32_t way_at;
        const float dt = now - way_at < 1000u ? (float)(now - way_at) * 0.001f : 0.0f;
        way_at = now;
        for (uint32_t c = 0; c < 3u; c++) {
            const float sc = (float)SCALE[c] * 0.01f;
            way[c] += dt * speed * sc;
            if (way[c] >= 300.0f)
                way[c] -= 300.0f;
            float pos = (float)AT[c] + way[c];
            pos -= fm_floorf(pos / 300.0f) * 300.0f;
            draw_cloud((float)pos - 40.0f, (float)(Y[c] + dy), sc, base, c);
        }
    } else {
        const float hat = sky_flare(LOOK_HAT, now, 90.0f);
        for (uint32_t i = 0; i < 56u; i++) { /* the stars: each comes out, shines a few seconds, fades and
                                              * comes out again elsewhere; twinkling, the brighter flashing at each
                                              * hi-hat; white, some bluish, some warm */
            const float period = 5.0f + 5.0f * ic_rnd(i * 3u + 1u);
            float ph = time / period + ic_rnd(i * 3u + 2u);
            const uint32_t cycle = (uint32_t)ph;
            ph -= (float)cycle;
            const float life = ph < 0.2f ? ph * 5.0f : ph < 0.7f ? 1.0f : ph < 0.9f ? (0.9f - ph) * 5.0f : 0.0f;
            if (life <= 0.0f)
                continue;
            const uint32_t h = ic_hash(i * 977u + cycle * 131u);
            const int32_t x = (int32_t)(h % 240u), y = 2 + (int32_t)((h >> 8) % 110u) + dy;
            if (y >= base - 4)
                continue;
            const int bright = i % 5u == 0u;
            const float tw = fm_minf(1.0f, ((0.7f + 0.3f * fm_sinf(time * 3.0f + (float)i * 1.7f)) +
                                            (bright ? hat * 0.8f : 0.0f)) * life);
            const uint16_t star = i % 7u == 3u ? RGB(200, 220, 255) : i % 7u == 5u ? RGB(255, 235, 200) : RGB(255, 255, 240);
            if (bright) {                    /* (a cross of light) */
                const uint16_t d = mix565(sky_at(y, base), star, (int32_t)(110.0f * tw));
                cv_rect(x - 1, y, 3, 1, d);
                cv_rect(x, y - 1, 1, 3, d);
            }
            cv_rect(x, y, 1, 1, mix565(sky_at(y, base), star, (int32_t)(256.0f * tw)));
        }
        {                                    /* now and then a shooting star, down to the left */
            const uint32_t n = (uint32_t)(time / 11.0f);
            const float f0 = (time - (float)n * 11.0f) / 0.7f;
            if (f0 < 1.0f) {
                const uint32_t h = ic_hash(n * 7919u + 17u);
                const float x0 = 60.0f + (float)(h % 150u), y0 = 4.0f + (float)((h >> 8) % 24u) + (float)dy;
                for (int32_t k = 0; k < 12; k++) {
                    const float f = f0 - (float)k * 0.03f;
                    const int32_t x = (int32_t)(x0 - f * 70.0f), y = (int32_t)(y0 + f * 30.0f);
                    if (f < 0.0f)
                        break;
                    if (y >= 0 && y < base)
                        cv_rect(x, y, 1, 1, mix565(sky_at(y, base), C_WHITE, 230 - k * 18));
                }
            }
        }
        draw_moon(196, 26 + dy, base, time);
    }
}

/* (the lake's) a turn in 256 steps: fm_sinf(i * 2 pi / 256), as it computes it (-ffp-contract=off, the FM-1 and the
 * simulator alike). In the flash since 0.63 (1 KB of RAM until then, filled at the lake's first frame) */
static const float LAKE_SIN[256] = {
    0.0f, 0.024541229f, 0.0490676761f, 0.0735645592f, 0.0980171412f, 0.122410677f,
    0.146730483f, 0.170961902f, 0.195090324f, 0.219101235f, 0.242980182f, 0.266712785f,
    0.290284663f, 0.313681751f, 0.336889893f, 0.359895021f, 0.382683426f, 0.40524134f,
    0.427555114f, 0.449611336f, 0.471396744f, 0.492898226f, 0.514102757f, 0.534997642f,
    0.555570245f, 0.575808167f, 0.59569931f, 0.615231633f, 0.634393334f, 0.653172851f,
    0.671558976f, 0.689540565f, 0.707106769f, 0.724247098f, 0.74095118f, 0.757208884f,
    0.773010433f, 0.78834641f, 0.803207576f, 0.817584813f, 0.831469655f, 0.84485352f,
    0.85772866f, 0.870086968f, 0.881921291f, 0.893224299f, 0.903989315f, 0.914209723f,
    0.923879564f, 0.932992816f, 0.941544056f, 0.949528217f, 0.956940353f, 0.963776112f,
    0.970031261f, 0.975702107f, 0.98078537f, 0.985277712f, 0.989176512f, 0.992479563f,
    0.995184779f, 0.997290492f, 0.99879545f, 0.999698818f, 1.00000012f, 0.999698877f,
    0.998795509f, 0.997290492f, 0.99518472f, 0.992479563f, 0.989176512f, 0.985277712f,
    0.980785251f, 0.975702167f, 0.970031261f, 0.963776052f, 0.956940413f, 0.949528277f,
    0.941544116f, 0.932992935f, 0.923879504f, 0.914209783f, 0.903989375f, 0.893224359f,
    0.881921232f, 0.870086968f, 0.85772866f, 0.84485358f, 0.831469536f, 0.817584932f,
    0.803207636f, 0.788346469f, 0.773010552f, 0.757208824f, 0.740951002f, 0.724247038f,
    0.707106829f, 0.689540446f, 0.671558917f, 0.65317291f, 0.634393275f, 0.615231633f,
    0.595699131f, 0.575808287f, 0.555570364f, 0.534997582f, 0.514102876f, 0.492898107f,
    0.471396744f, 0.449611485f, 0.427554995f, 0.405241221f, 0.382683456f, 0.35989517f,
    0.336889803f, 0.313681811f, 0.290284902f, 0.266712785f, 0.242980331f, 0.219101176f,
    0.195090666f, 0.170961902f, 0.146730483f, 0.122410826f, 0.0980170369f, 0.0735644847f,
    0.0490676612f, 0.0245414507f, -3.7450701e-07f, -0.0245416351f, -0.0490680262f, -0.0735648423f,
    -0.0980175734f, -0.122411177f, -0.146730646f, -0.170962065f, -0.195090637f, -0.21910134f,
    -0.242980301f, -0.266713113f, -0.290285021f, -0.313681781f, -0.33689025f, -0.359895319f,
    -0.382683575f, -0.405241519f, -0.427555442f, -0.449611604f, -0.471397012f, -0.492898375f,
    -0.514103115f, -0.534997702f, -0.555570424f, -0.575808525f, -0.59569937f, -0.615231752f,
    -0.634393513f, -0.653173149f, -0.671559036f, -0.689540803f, -0.707107008f, -0.724247396f,
    -0.74095118f, -0.757208824f, -0.773010552f, -0.788346529f, -0.803207636f, -0.817585051f,
    -0.831469774f, -0.844853878f, -0.85772866f, -0.870086968f, -0.881921351f, -0.893224359f,
    -0.903989553f, -0.914209902f, -0.923879802f, -0.932992876f, -0.941544116f, -0.949528277f,
    -0.956940353f, -0.963776052f, -0.970031321f, -0.975702226f, -0.98078531f, -0.985277712f,
    -0.989176452f, -0.992479503f, -0.99518472f, -0.997290432f, -0.99879545f, -0.999698758f,
    -1.00000012f, -0.999698818f, -0.998795509f, -0.997290432f, -0.99518472f, -0.992479563f,
    -0.989176512f, -0.985277712f, -0.980785251f, -0.975702167f, -0.970031202f, -0.963775992f,
    -0.956940234f, -0.949528217f, -0.941544056f, -0.932992816f, -0.923879504f, -0.914209723f,
    -0.903989196f, -0.89322412f, -0.881921291f, -0.870086968f, -0.857728601f, -0.84485352f,
    -0.831469476f, -0.817584634f, -0.803207576f, -0.78834641f, -0.773010433f, -0.757208765f,
    -0.740951002f, -0.724246919f, -0.707106531f, -0.689540625f, -0.671558976f, -0.653172791f,
    -0.634393215f, -0.615231454f, -0.595699072f, -0.575807929f, -0.555570304f, -0.534997642f,
    -0.514102697f, -0.492898047f, -0.471396565f, -0.449611068f, -0.427554756f, -0.40524137f,
    -0.382683396f, -0.359894961f, -0.336889714f, -0.313681513f, -0.290284395f, -0.266712397f,
    -0.242980212f, -0.219101205f, -0.195090219f, -0.170961723f, -0.146730244f, -0.122410379f,
    -0.0980167761f, -0.0735645965f, -0.0490676388f, -0.0245411228f,
};
