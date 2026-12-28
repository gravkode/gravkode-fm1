/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The selected track's level; the FX pages' lake (what is sent in, its rings and echoes); the ARP pages.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* the selected track's level, six segments in its colour: in HOME's bottom band, at its right */
#define LEVEL_X 192                          /* (0.29.3: under CPU, their edges in line) */
#define LEVEL_Y 21
static void draw_level(int32_t x, int32_t y)
{
    const int32_t lv = (int32_t)(ui.level[track_sel] * 6.0f + 0.5f);
    for (int32_t k = 0; k < 6; k++)
        cv_rect(x + k * 7, y, 5, 8, k < lv ? TRACK_HUE[track_sel] : C_LINE);
}

/* the effect's pages (HALL, TAPE, ECHO): a lake under HOME's terricons (0.47: HOME's scene, ui/scene.c
 * scene_lake: its terricons, the mine far off, the sky as SKY has it), moving with their tracks as they do there,
 * mirrored in it. What goes into the effect drops into the water, a white ring as strong as it is loud; ECHO's
 * repeats follow it, TIME apart, rings of the theme's colour, each weaker by FEEDBACK; HALL's tail ripples on while
 * it sounds, fainter rings, as many as DIFFUSE makes them, brighter as TONE is (darker and softer when not), carried
 * further as TIME is longer. MOD sways the rings and, while the water moves, the terricons' reflections; QUALITY shows as
 * the medium: VINTAGE's rings on a 2-pixel grid, CLEAN TAPE's wavering, DIRTY TAPE's broken up (2-pixel blocks 3
 * apart) over a grain. The page's own part is the brighter: HALL's tail, ECHO's repeats (TAPE: both). The drops and
 * the tail as the effect hears them (grav_fx_meters), the repeats from the drops: nothing sent, still water, nothing
 * redrawn */
#define LAKE_Y 24                            /* the scene's top in the page, its name over it: redrawn from here */
#define LAKE_HORIZON 86                      /* the shore: the far bank's foot, the water's top */
#define LAKE_CY 116                          /* the rings' centre */
#define LAKE_RINGS 96
#define LAKE_TRAINS 8
#define LAKE_SPEED 0.052f                    /* a ring's growth, px a ms */
#define LAKE_LIFE 2850u                      /* ms: by then it has gone off the screen (150 px) */
enum { RING_DROP = 1, RING_ECHO, RING_HALL };
static struct {
    uint32_t at[LAKE_RINGS];                 /* when each ring began */
    uint8_t amp[LAKE_RINGS], kind[LAKE_RINGS];   /* its strength (255 the most), RING_* (0: none) */
    uint8_t next;                            /* the slot the next one takes (the oldest's) */
    uint8_t drop_slot;                       /* the last drop's: it grows while its onset rises */
    struct {                                 /* a drop's echoes to come: */
        uint32_t at;                         /* the drop's time */
        float a, g;                          /* the first repeat's strength against the drop's, the next's against it */
        uint8_t k, slot;                     /* the next repeat (1 the first); the drop's ring */
    } train[LAKE_TRAINS];
    uint8_t train_next;
    float in, hall, ref;                     /* the levels followed; ref the drops' (the tail seen against it) */
    uint32_t drop_at, ripple_at, heard;      /* the last drop, the tail's next ripple; the last frame */
    uint32_t drops, echoes, ripples;         /* rings begun (the tests) */
    uint8_t shown;                           /* the water was moving at the last frame drawn */
} lake;

static uint32_t lake_ring(uint32_t kind, float a, uint32_t at)
{
    const uint32_t i = lake.next;
    lake.next = (uint8_t)((i + 1u) % LAKE_RINGS);
    lake.at[i] = at;
    lake.amp[i] = (uint8_t)(fm_minf(a, 1.0f) * 255.0f + 0.5f);
    lake.kind[i] = (uint8_t)kind;
    return i;
}

/* a drop: what is sent rises well over its slow follower (which takes ~80 ms to climb to it: a rise over a few frames
 * is still one). Its ring grows while the level rises still, 40 ms at least and up to 200 (a chord's notes, a slow
 * attack: one drop), the follower held up with it: the next drop only once it has fallen (over ~150 ms) and risen
 * again. Its echoes set going: the first as ECHO's AMOUNT sends (its square, seen to the 0.25th), each next weaker
 * by FEEDBACK's loop (a tape's a little over, as grav_fx.cpp; seen to the 0.35th) */
static void lake_drop(float p, uint32_t now, float dt, int shown)
{
    const float a = p / (p + 0.03f);
    if (now - lake.drop_at < 200u && (now - lake.drop_at < 40u || p >= lake.in)) {
        if (lake.kind[lake.drop_slot] == RING_DROP && lake.at[lake.drop_slot] == lake.drop_at &&
            a * 255.0f > (float)lake.amp[lake.drop_slot])
            lake.amp[lake.drop_slot] = (uint8_t)(fm_minf(a, 1.0f) * 255.0f);
        lake.in = fm_maxf(lake.in, p);
    } else if (p > 0.003f && p > 1.5f * lake.in + 0.002f && now - lake.drop_at >= 60u) {
        lake.drop_at = now;
        lake.in = p;
        if (shown) {
            const float e = (float)fx_params[FX_ECHO] * 0.01f;
            const float fb = (float)fx_params[FX_FEEDBACK] * (fx_quality >= GRAV_FX_CLEAN_TAPE ? 0.0104f : 0.0097f);
            lake.drop_slot = (uint8_t)lake_ring(RING_DROP, a, now);
            lake.drops++;
            if (e > 0.0f) {
                const uint32_t n = lake.train_next;
                lake.train_next = (uint8_t)((n + 1u) % LAKE_TRAINS);
                lake.train[n].at = now;
                lake.train[n].a = fm_sqrtf(e);
                lake.train[n].g = fb > 0.0f ? fm_powf(fm_minf(fb, 0.99f), 0.35f) : 0.0f;
                lake.train[n].k = 1;
                lake.train[n].slot = lake.drop_slot;
            }
        }
    } else
        lake.in = p > lake.in ? lake.in + (p - lake.in) * (1.0f - fm_expf(-dt / 80.0f)) : lake.in * fm_expf(-dt / 150.0f);
}

/* the drops' echoes come due: TIME apart (as the effect plays it: fitted to its line), each a ring from its own
 * time; a train ends once its repeats are too faint to see */
static void lake_echoes(uint32_t now, int shown)
{
    const float ms = grav_echo_heard((uint32_t)fx_params[FX_ECHO_TIME], (float)seq_bpm(&seq)) * 1000.0f;
    for (uint32_t n = 0; n < LAKE_TRAINS; n++) {
        if (lake.train[n].a <= 0.0f)
            continue;
        while (lake.train[n].k < 200u) {
            const uint32_t due = lake.train[n].at + (uint32_t)((float)lake.train[n].k * ms + 0.5f);
            if ((int32_t)(now - due) < 0)
                break;
            const uint32_t d = lake.train[n].slot;   /* (the drop's strength, once it has grown) */
            const float drop = lake.kind[d] == RING_DROP && lake.at[d] == lake.train[n].at ? (float)lake.amp[d] / 255.0f : 0.5f;
            const float a = fm_sqrtf(drop) * lake.train[n].a;
            if (a < 0.04f || !shown) {
                lake.train[n].a = 0.0f;
                break;
            }
            if (now - due < LAKE_LIFE) {
                lake_ring(RING_ECHO, a, due);
                lake.echoes++;
            }
            lake.train[n].a *= lake.train[n].g;
            lake.train[n].k++;
        }
    }
}

/* the effect's levels since the last frame (taken every frame, whatever the page: none left over): the drops, their
 * echoes; HALL's tail a ripple every 1 / (2 + 6 DIFFUSE) s while it sounds, as strong as it is against the drops.
 * Rings begin only on the effect's pages, nothing over them */
static void lake_listen(uint32_t now)
{
    float in, hall;
    grav_fx_meters(&in, &hall);
    const float dt = (float)(now - lake.heard);
    lake.heard = now;
    const int shown = IS_FX_PAGE(active_page) && !list_open() && !ui.splash_until;
    lake.ref = fm_maxf(in, lake.ref * fm_expf(-dt / 3000.0f));
    lake_drop(in, now, dt, shown);
    lake_echoes(now, shown);
    lake.hall = fm_maxf(hall, lake.hall * fm_expf(-dt / 60.0f));
    if ((int32_t)(now - lake.ripple_at) >= 0) {
        lake.ripple_at = now + 1000u / (2u + 6u * (uint32_t)fx_params[FX_DIFFUSE] / 100u);
        const float a = 0.6f * fm_sqrtf(fm_minf(lake.hall / fm_maxf(lake.ref, 0.02f), 1.0f));
        if (shown && a >= 0.04f) {
            lake_ring(RING_HALL, a, now);
            lake.ripples++;
        }
    }
}

static int lake_moving(uint32_t now)         /* a ring still on the water */
{
    for (uint32_t i = 0; i < LAKE_RINGS; i++)
        if (lake.kind[i] && now - lake.at[i] < LAKE_LIFE)
            return 1;
    return 0;
}

static int32_t lake_snap(float v, int32_t s)  /* to the medium's steps of s pixels */
{
    return s > 1 ? (int32_t)(v / (float)s + 0.5f) * s : (int32_t)(v + 0.5f);
}

/* a ring's point: by night lit on the dark water (c, the brighter of each channel); by day over the bright water, its
 * colour (base) mixed in by a / 256 */
static inline void lake_px(int32_t x, int32_t y, uint16_t c, uint16_t base, int32_t a, int day)
{
    if (day)
        cv_rect(x, y, 1, 1, mix565(cv_get(x, y), base, a));
    else
        cv_glow(x, y, c);
}

/* the lake, its rows from LAKE_Y down to the page's foot (dy: the canvas's top row less the page's) */
#include "miner.c"
#include "bus_page.c"
static void draw_lake(int32_t dy, uint32_t now)
{
    if (active_page == PAGE_MASTER) {
        miner_draw(LAKE_Y + dy, now);
        return;
    }
    if (IS_BUS_PAGE(active_page)) {          /* (1.4) */
        bus_draw(LAKE_Y + dy);
        return;
    }
    const float time = (float)(now % 600000u) * 0.001f;
    const float mod = (float)fx_params[FX_MOD] * 0.01f, tone = (float)fx_params[FX_TONE] * 0.01f;
    const float reach = 35.0f + 1.3f * (float)fx_params[FX_HALL_TIME];
    const uint32_t q = (uint32_t)fx_quality;
    const int32_t hy = LAKE_HORIZON + dy, cy = LAKE_CY + dy, step = q == GRAV_FX_VINTAGE ? 2 : q == GRAV_FX_DIRTY_TAPE ? 3 : 1;
    const int32_t block = q == GRAV_FX_DIRTY_TAPE ? 2 : 1;
    const float hall_k = active_page == PAGE_FX_HALL ? 1.0f : active_page == PAGE_FX_TAPE ? 0.8f : 0.4f;
    const float echo_k = active_page == PAGE_FX_ECHO ? 1.0f : active_page == PAGE_FX_TAPE ? 0.85f : 0.55f;
    const uint16_t hall_c = mix565(C_AMB, C_WHITE, (int32_t)(tone * 154.0f));
    const int day = set.sky == SKY_DAY;
    float stir = 0.0f;                       /* how much the water moves: its rings' strength */
    for (uint32_t i = 0; i < LAKE_RINGS; i++)
        if (lake.kind[i] && now - lake.at[i] < LAKE_LIFE)
            stir += (float)lake.amp[i] * (1.0f / 255.0f) * fm_expf(-(float)(now - lake.at[i]) * (1.0f / 900.0f));
    stir = fm_minf(stir, 1.0f);
    /* HOME's town across the pond (ui/scene.c): its terricons, smaller, growing as they sound; all of it
     * mirrored in the water, swaying with MOD while the water moves */
    scene_lake(LAKE_Y, LAKE_HORIZON, 144, dy, now, mod * 2.5f * stir);
    /* the rings, the newest first, up to a frame's points */
    int32_t budget = 12000;
    for (uint32_t n = 0; n < LAKE_RINGS && budget > 0; n++) {
        const uint32_t i = (lake.next + LAKE_RINGS - 1u - n) % LAKE_RINGS, age = now - lake.at[i];
        if (!lake.kind[i] || age >= LAKE_LIFE)
            continue;
        const float r = 2.0f + (float)age * LAKE_SPEED;
        const int hall = lake.kind[i] == RING_HALL, echo = lake.kind[i] == RING_ECHO;   /* (the tail's fading as far
                                                       * as TIME carries it; a drop's soon, near; an echo's further, a
                                                       * row thicker) */
        const float k = (float)lake.amp[i] * (1.0f / 255.0f) * fm_expf(-r / (hall ? reach : echo ? 110.0f : 70.0f)) *
                        (hall ? hall_k : echo ? echo_k : 0.85f);
        if (k < 0.03f)
            continue;
        const uint16_t base = lake.kind[i] == RING_DROP ? C_WHITE : lake.kind[i] == RING_ECHO ? C_HI : hall_c;
        const uint16_t c = mix565(C_BLACK, base, (int32_t)(fm_minf(k, 1.0f) * 256.0f)), soft = mix565(C_BLACK, c, 128);
        const int32_t ka = (int32_t)(fm_minf(k, 1.0f) * 220.0f);   /* (by day: the ring over the bright water, not lit
                                                                      * on it) */
        const uint32_t pts = r * 4.4f < 24.0f ? 24u : (uint32_t)(r * 4.4f);   /* (about its perimeter: whole) */
        /* round it by turning a point: cos, sin a step at a time (and three times as fast, from its own phase, for
         * MOD's sway of its radius) */
        const float d = 6.2831853f / (float)pts, cd = fm_cosf(d), sd = fm_sinf(d), cd3 = fm_cosf(3.0f * d),
                    sd3 = fm_sinf(3.0f * d), ph = time * 2.2f + (float)i * 0.37f;
        float c1 = 1.0f, s1 = 0.0f, c3 = fm_cosf(ph), s3 = fm_sinf(ph);
        budget -= (int32_t)pts * block * block;
        for (uint32_t j = 0; j < pts; j++) {
            const float w = r * (1.0f + 0.07f * mod * s3);
            const float fx = 120.0f + w * c1;
            float fy = (float)cy + 0.3f * w * s1;
            if (q == GRAV_FX_CLEAN_TAPE)
                fy += LAKE_SIN((uint32_t)(time * 244.5f + fx * 2.04f) & 255u) * mod * 0.8f;
            const int32_t x = lake_snap(fx, q == GRAV_FX_VINTAGE ? 1 : step), y = lake_snap(fy, step);
            if (y > hy + 1) {
                for (int32_t by = 0; by < block; by++)   /* (DIRTY TAPE: coarse pixels, broken up) */
                    for (int32_t bx = 0; bx < block; bx++)
                        lake_px(x + bx, y + by, c, base, ka, day);
                if (echo)
                    lake_px(x, y + block, c, base, ka, day);
                else if (tone < 0.45f)       /* dark: softer, a row thicker */
                    lake_px(x, y + block, soft, base, ka / 2, day);
            }
            const float c1n = c1 * cd - s1 * sd, c3n = c3 * cd3 - s3 * sd3;
            s1 = s1 * cd + c1 * sd;
            c1 = c1n;
            s3 = s3 * cd3 + c3 * sd3;
            c3 = c3n;
        }
    }
    if (q == GRAV_FX_DIRTY_TAPE && stir > 0.05f)   /* DIRTY TAPE's grain on the moving water */
        for (uint32_t i = 0; i < 60u; i++) {
            const uint32_t h = ic_hash(now * 131u + i * 977u);
            lake_px((int32_t)(h % 240u), hy + 2 + (int32_t)((h >> 8) % (uint32_t)(144 - LAKE_HORIZON - 2)), C_DIM, C_DIM, 110,
                    day);
        }
    {                                        /* the track, over the sky, as every page has it (0.50; the page's name
                                              * until 0.49: the tabs over it now); its shadow: readable by day */
        const char *e = grav_engine_name(engine_shown());
        const int32_t x = 8 + text_w(&FONT_XS, TRACK_NAME[track_sel]) + 5;
        cv_text(9, 25 + dy, &FONT_XS, TRACK_NAME[track_sel], C_BLACK);
        cv_text(x + 1, 25 + dy, &FONT_XS, e, C_BLACK);
        cv_text(8, 24 + dy, &FONT_XS, TRACK_NAME[track_sel], C_WHITE);
        cv_text(x, 24 + dy, &FONT_XS, e, C_HI);
    }
}

/* the ARP pages: the selected track's arp as a ladder, its order across (a column a note, as RATE plays them;
 * CHORD: a column an octave, its notes stacked), each note a bar as high as its pitch, in the track's colour; the
 * note playing white, fading, a line down from it. Nothing held: the last chord's ladder (a C major one's), dim, and
 * how to fill it;
 * MODE OFF: dimmer still. A drum track has none. Redrawn alone as it plays (arp_frame) */
#define ARP_Y 40                             /* the ladder's top in the page: redrawn from here */
static void draw_arp_ladder(int32_t dy, uint32_t now)
{
    const uint32_t t = track_sel;
    const int32_t top = ARP_Y + 6 + dy, bottom = ARP_Y + 82 + dy;
    if (SYNTH_IS_DRUM(t)) {
        cv_text(120 - text_w(&FONT_XS, "NO ARP ON A DRUM TRACK") / 2, ARP_Y + 34 + dy, &FONT_XS, "NO ARP ON A DRUM TRACK",
                C_DIM);
        return;
    }
    seq_arp_t a = seq.arp[t];
    const uint32_t mode = arp_mode(t);
    const int ghost = a.n == 0u;
    if (ghost) {                             /* (nothing held: the last chord played, its shape; a C major one) */
        static const uint8_t TRIAD[3] = {60, 64, 67};
        a.n = (uint8_t)(ui.last_n > 1u ? ui.last_n : 3u);
        for (uint32_t k = 0; k < a.n && k < SEQ_NOTES; k++)
            a.note[k] = ui.last_n > 1u ? ui.last_chord[k] : TRIAD[k];
    }
    a.mode = (uint8_t)(mode == SEQ_ARP_OFF || mode == SEQ_ARP_RANDOM || mode == SEQ_ARP_CHORD ? SEQ_ARP_UP : mode);
    a.octaves = (uint8_t)arp_octaves(t);
    uint8_t order[SEQ_ARP_ORDER];
    const uint32_t n = seq_arp_order(&a, order), cols = mode == SEQ_ARP_CHORD ? a.octaves : n;
    if (!n)
        return;
    int32_t lo = 127, hi = 0;
    for (uint32_t i = 0; i < n; i++) {
        lo = order[i] < lo ? order[i] : lo;
        hi = order[i] > hi ? order[i] : hi;
    }
    const int32_t range = hi - lo < 12 ? 12 : hi - lo;
    int32_t at = -1;                         /* the column playing */
    if (!ghost && mode != SEQ_ARP_OFF && a.last != 0xFFu) {
        if (mode == SEQ_ARP_CHORD)
            at = (int32_t)((a.pos + a.octaves - 1u) % a.octaves);
        else if (mode == SEQ_ARP_RANDOM) {
            for (uint32_t i = 0; i < n && at < 0; i++)
                if (order[i] == a.last)
                    at = (int32_t)i;
        } else
            at = (int32_t)((a.pos + n - 1u) % n);
    }
    const int32_t w = 224 / (int32_t)cols > 14 ? 14 : 224 / (int32_t)cols, x0 = 8 + (224 - w * (int32_t)cols) / 2;
    const int32_t flash = flash256(now - ui.arp_at, 250u);
    const uint16_t hue = TRACK_HUE[t], base = ghost || mode == SEQ_ARP_OFF ? (mode == SEQ_ARP_OFF ? C_LINE : C_DIM) :
                                                                             mix565(C_BLACK, hue, 150);
    for (int32_t c = 0; c < (int32_t)cols; c++) {
        const int32_t x = x0 + c * w;
        cv_rect(x + w / 2, bottom + 4, 1, c % 4 ? 2 : 4, C_LINE);   /* (a tick a note, longer each fourth) */
        if (c == at)                         /* (the column playing: a line down from it) */
            cv_rect(x + w / 2, top, 1, bottom - top + 2, mix565(C_BLACK, hue, 60 + flash / 3));
        for (uint32_t k = 0; k < (mode == SEQ_ARP_CHORD ? a.n : 1u); k++) {
            const int32_t note = mode == SEQ_ARP_CHORD ? (int32_t)a.note[k] + 12 * c : (int32_t)order[c];
            const int32_t y = bottom - (note - lo) * (bottom - top) / range;
            cv_rect(x + 1, y - 1, w - 2 > 2 ? w - 2 : 2, 3, c == at ? mix565(hue, C_WHITE, 120 + flash / 2) : base);
        }
    }
    {                                        /* the lowest note and the highest, at the left */
        char b[6];
        note_name(lo, b);
        cv_text(x0 - 2 - text_w(&FONT_T, b) < 0 ? 0 : x0 - 2 - text_w(&FONT_T, b), bottom - 5, &FONT_T, b, C_DIM);
        note_name(lo + (hi - lo), b);
        if (hi > lo)
            cv_text(x0 - 2 - text_w(&FONT_T, b) < 0 ? 0 : x0 - 2 - text_w(&FONT_T, b), top - 6, &FONT_T, b, C_DIM);
    }
    if (mode == SEQ_ARP_OFF || ghost) {
        const char *m = mode == SEQ_ARP_OFF ? "MODE OFF" : "PLAY KEYS OR A CHORD STEP";
        cv_text(120 - text_w(&FONT_T, m) / 2, bottom + 7, &FONT_T, m, C_GRAY);
    }
}

/* (1.11) EUCLID's round: its steps on a ring from the top clockwise, the hits big, the one playing lit; how many of how
 * many in the middle */
static void draw_ring(int32_t cx, int32_t cy, int32_t r, uint16_t hue)
{
    const uint32_t n = euclid_value(EU_STEPS), hits = euclid_value(EU_HITS),
                   at = seq.playing ? (uint32_t)seq.step[track_sel] % n : n;
    const int32_t big = n > 32u ? 3 : n > 20u ? 5 : 7;
    char b[8];
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t a = i * 256u / n;
        const int32_t d = hits && euclid_hit(i) ? big : big > 3 ? 3 : 1,
                      x = cx + (int32_t)(LAKE_SIN(a) * (float)r * 1.6f), y = cy - (int32_t)(LAKE_SIN((a + 64u) & 255u) * (float)r);
        cv_rect(x - d / 2, y - d / 2, d, d, i == at ? C_WHITE : d == big ? hue : C_DIM);
    }
    int_text((int32_t)hits, b);
    text_num(b, "/", (int32_t)n);
    cv_text(cx - text_w(&FONT_S, b) / 2, cy - 9, &FONT_S, b, hits ? C_WHITE : C_GRAY);
}

/* RANDOM (1.2): the selected track's steps of its LENGTH, side by side: a synth track's notes by their pitch, where
 * they were (RANDOM's start) dim behind them, over their velocities as bars; a drum track's velocities alone, the hits
 * it had not dimmer. The one playing lit; a mark at the foot of a step with locks. EUCLID: its ring over the velocities */
static void draw_random(int32_t dy, uint32_t now)
{
    const uint32_t t = track_sel, ring = active_page == PAGE_EUCLID, drum = SYNTH_IS_DRUM(t) || ring;
    const int32_t len = (int32_t)TRK.length;
    const seq_step_t *was = random_on() || vary_on(VARY_EUCLID) ? undo_pat.track[t].step : TRK.step;
    const int32_t top = ARP_Y + 4 + dy, foot = ARP_Y + 96 + dy, bars = drum && !ring ? 88 : 24, w = 224 / len > 14 ? 14 : 224 / len,
                  x0 = 8 + (224 - w * len) / 2;
    const int32_t at = seq.playing ? seq.step[t] : -1, hit = flash256(now - ui.hit_at[t], 200u);
    const uint16_t hue = seq.mute >> t & 1u ? C_GRAY : TRACK_HUE[t];
    if (ring)
        draw_ring(120, top + 28, 26, hue);
    int32_t lo = 127, hi = 0, any = 0;
    for (int32_t i = 0; i < len; i++)
        for (uint32_t b = 0; b < 2u; b++) {
            const seq_step_t *s = b ? &was[i] : &TRK.step[i];
            any |= s->on;
            for (uint32_t k = 0; s->on && k < s->n; k++) {
                lo = s->note[k] < lo ? s->note[k] : lo;
                hi = s->note[k] > hi ? s->note[k] : hi;
            }
        }
    if (!any && !drum) {
        cv_text(120 - text_w(&FONT_XS, "NO STEPS TO VARY YET") / 2, ARP_Y + 40 + dy, &FONT_XS, "NO STEPS TO VARY YET", C_GRAY);
        return;
    }
    const int32_t range = hi - lo < 12 ? 12 : hi - lo, tall = foot - bars - 8 - top;
    for (int32_t i = 0; i < len; i++) {
        const seq_step_t *s = &TRK.step[i], *o = &was[i];
        const int32_t x = x0 + i * w, bw = w > 3 ? w - 1 : w > 1 ? 2 : 1;
        const uint16_t c = at == i ? mix565(hue, C_WHITE, 90 + hit * 160 / 256) : hue;
        cv_rect(x, foot + 1, bw, i % 4 ? 1 : 2, at == i ? C_WHITE : C_LINE);
        if (!drum)
            for (uint32_t b = 0; b < 2u; b++) {   /* (where they were, then where they are) */
                const seq_step_t *n = b ? s : o;
                const int32_t to = i + n->len > len ? len : i + n->len, nw = (to - i - 1) * w + bw;
                for (uint32_t k = 0; n->on && k < n->n; k++)
                    cv_rect(x, top + tall - ((int32_t)n->note[k] - lo) * tall / range, nw, 3, b ? c : RGB(52, 52, 62));
            }
        if (s->on) {
            const int32_t h = 1 + (int32_t)s->vel * (bars - 1) / 127, h0 = o->on ? 1 + (int32_t)o->vel * (bars - 1) / 127 : 0;
            if (h0 > h)                      /* (as loud as it was) */
                cv_rect(x, foot - h0, bw, h0 - h, RGB(40, 40, 48));
            cv_rect(x, foot - h, bw, h, o->on ? mix565(C_BLACK, c, 170) : mix565(C_BLACK, c, 110));
        }
        if (seq_lock_mask(&seq.pat, t, (uint32_t)i, 0))
            cv_rect(x, foot + 4, bw, 2, C_HI);
    }
}

/* KEYS (1.12): the keys as they are, each white one with its note; with SCALE on the ROOT's in the track's colour and the
 * black ones out. Over them the notes of the key pressed last, while it is held, or the scale */
static void draw_keys_page(int32_t dy)
{
    const int32_t top = ARP_Y + 34 + dy;
    const uint16_t hue = TRACK_HUE[track_sel];
    const uint32_t n = bits_of(SCALE_MASK[scale_type()]);
    const int scale = scale_keys();
    char b[24];
    b[0] = 0;
    if (ui.key_on >> ui.last_key & 1u) {     /* the key pressed last: its notes */
        uint8_t c[SEQ_NOTES];
        const uint32_t of = key_notes((uint32_t)ui.last_key, c);
        for (uint32_t i = 0; i < of; i++) {
            char t[6];
            note_name(c[i], t);
            text_cat(b, i ? " " : "");
            text_cat(b, t);
        }
    } else if (scale) {
        text_cat(b, pitch_name((int32_t)scale_root()));
        text_cat(b, " ");
        text_cat(b, SCALE_NAME[scale_type()]);
    }
    cv_text(120 - text_w(&FONT_S, b) / 2, ARP_Y + 6 + dy, &FONT_S, b, ui.key_on ? C_WHITE : C_GRAY);
    for (uint32_t i = 0; i < 16u; i++) {
        const uint32_t k = WHITE_KEYS[i];
        const int32_t x = 8 + (int32_t)i * 14;
        const int on = (int)(ui.key_on >> k & 1u), root = scale && i % n == 0u;
        const char *const p = pitch_name(scale ? key_note(i) : 53 + (int32_t)k);
        cv_rect(x, top, 13, 54, on ? C_WHITE : root ? hue : RGB(60, 60, 70));
        cv_text(x + (13 - text_w(&FONT_T, p)) / 2, top + 42, &FONT_T, p, on || root ? C_BLACK : C_WHITE);
    }
    for (uint32_t i = 0; i < 11u; i++) {
        const uint32_t k = BLACK_KEYS[i];
        uint32_t w = 0;                      /* (the white one after it) */
        while (WHITE_KEYS[w] < k)
            w++;
        cv_rect(4 + (int32_t)w * 14, top, 7, 30, ui.key_on >> k & 1u ? C_WHITE : C_BLACK);
        if (!scale)
            cv_rect(5 + (int32_t)w * 14, top, 5, 29, ui.key_on >> k & 1u ? C_WHITE : C_GRAY);
    }
}

static void draw_arp_body(int32_t dy)
{
    if (IS_VARY_PAGE(active_page))
        draw_random(dy, plat_ms());
    else if (active_page == PAGE_KEYS && !SYNTH_IS_DRUM(track_sel))
        draw_keys_page(dy);
    else
        draw_arp_ladder(dy, plat_ms());
}

static void draw_arp_page(void)
{
    draw_track_line(24);                     /* (0.50: the page's name until 0.49) */
    if (active_page <= PAGE_ARP_2 && !SYNTH_IS_DRUM(track_sel) && arp_hold(track_sel))
        cv_text(232 - text_w(&FONT_XS, "HOLD"), 24, &FONT_XS, "HOLD", arp_of(track_sel)->latched ? C_HI : C_DIM);
    draw_arp_body(0);
}

/* the effect's page: the lake (its name in it), drawn as its frames are (fx_frame): from LAKE_Y, nothing over the
 * page's top line */
static void draw_fx_page(void)
{
    cv_band(LAKE_Y, 144 - LAKE_Y);
    draw_lake(-LAKE_Y, plat_ms());
    cv_band(0, 144);
}
