/* SPDX-License-Identifier: MPL-2.0 */
/* LIVE's page: the scene, an ore cart going through the two bars; under it what the effect held does with each
 * sixteenth; the tracks (a square a synth, a disc a drum, hollow: muted), each over its key; the effects over theirs */
#define LV_STRIP 93                          /* the scene and the two bars: drawn alone as the song goes on */

static float live_pos(void)                  /* where the song is in the two bars, 0..32 sixteenths */
{
    if (!seq.playing || seq.count_in || !seq.count)
        return 0.0f;
    const int32_t st = seq_step_q8(&seq), due = seq.due_q8;
    const float into = seq.ext ? (float)(seq.ext_ticks % 6u) / 6.0f : 1.0f - (float)due / (float)st;   /* (a clock in: by its ticks) */
    return (float)((seq.count - 1u) % CUT_STEPS) + fm_clampf(into, 0.0f, 0.99f);
}

static float live_wrap(float a, float n) { return a - fm_floorf(a / n) * n; }

/* the cart, in sixteenths: with the song, and as the effect takes it back, turns it round or stops it */
static float live_cart(float pos, uint32_t now)
{
    const uint32_t fine = cuts_span(0, 0).fine;
    const float step = fm_floorf(pos), in = pos - step;
    if (perf.fx == CUT_STOP) {               /* (two beats to a stop, half as far) */
        const float n = (float)(16u >> fine);
        const float u = fm_minf(1.0f, (float)(now - perf.fx_at) * (float)seq_bpm(&seq) / (15000.0f * n));
        return live_wrap(perf.from + n * (u - 0.5f * u * u), (float)CUT_STEPS);
    }
    if (perf.fx == CUT_LOOP_8 || perf.fx == CUT_LOOP_16) {
        const float n = (perf.fx == CUT_LOOP_8 ? 4.0f : 2.0f) / (float)(1u << fine);
        return live_wrap(perf.from + live_wrap(live_wrap(pos - perf.from, (float)CUT_STEPS), n), (float)CUT_STEPS);
    }
    const char m = grav_cut_mark(perf.fx, (uint32_t)step);
    return m == 'r' || m == 'R' ? step + 2.0f * live_wrap(in * (float)((m == 'R' ? 2u : 1u) << fine), 1.0f) :
           m == 'b' ? step + 2.0f * (1.0f - in) : pos;
}

static void live_mark(int32_t x, int32_t y, char m, int beat, uint16_t c)   /* a sixteenth of the strip */
{
    if (m == '.')
        cv_rect(x, y + (beat ? 5 : 8), 5, beat ? 6 : 3, c);
    else if (m == 'u' || m == 'd')           /* an octave: high, low */
        cv_rect(x, y + (m == 'd' ? 6 : 0), 5, 5, c);
    else if (m == 'b')                       /* backwards: falling away */
        for (int32_t k = 0; k < 5; k++)
            cv_rect(x + k, y + 2 * k, 1, 11 - 2 * k, c);
    else if (m == 'g') {                     /* cut short */
        cv_rect(x, y, 2, 11, c);
        cv_rect(x + 3, y + 7, 2, 4, c);
    } else                                   /* again: two, three hits */
        for (int32_t k = 0; k < 5; k += m == 'R' ? 2 : 3)
            cv_rect(x + k, y, m == 'R' ? 1 : 2, 11, c);
}

static void live_strip(void)
{
    static const char *const NAME[CUTS] = {"", "CUT 1", "CUT 2", "CUT 3", "CUT 4", "LOOP 1/8", "LOOP 1/16", "REVERSE", "TAPE STOP"};
    const uint32_t now = plat_ms(), fx = perf.fx;
    const float pos = live_pos();
    const int32_t at = seq.playing ? (int32_t)pos : -1;
    perf.at = now;
    scene_live(now, 10.0f + 7.0f * live_cart(pos, now), fx ? 1.0f : 0.0f);
    if (fx) {
        const int32_t x = 120 - text_w(&FONT_L, NAME[fx]) / 2;
        cv_text(x + 2, 4, &FONT_L, NAME[fx], C_BLACK);
        cv_text(x, 2, &FONT_L, NAME[fx], C_WHITE);
    }
    for (int32_t i = 0; i < (int32_t)CUT_STEPS; i++) {
        const char m = grav_cut_mark(fx, (uint32_t)i);
        const int been = i <= at;
        live_mark(8 + 7 * i, 78, m, i % 4 == 0,
                  m == '.' ? (been ? C_GRAY : C_DIM) : been ? C_HI : mix565(C_BLACK, C_HI, 130));
        if (i == at)
            cv_rect(8 + 7 * i, 90, 5, 2, C_WHITE);
    }
}

static uint8_t perf_hot;                     /* the knobs whose names were drawn lit (1.6.1: the page again as they go out) */

static uint8_t perf_turned(void)
{
    uint8_t m = 0;
    for (uint32_t i = 0; i < 4u; i++)
        m |= (uint8_t)((knob_since(i) < 500u) << i);
    return m;
}

static void live_mid(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(x - text_w(f, s) / 2, y, f, s, c);
}

static void perf_draw(void)
{
    static const char *const NAME[8][2] = {{"CUT", "1"}, {"CUT", "2"}, {"CUT", "3"}, {"CUT", "4"}, {"LOOP", "1/8"},
                                           {"LOOP", "1/16"}, {"", "REV"}, {"TAPE", "STOP"}};
    live_strip();
    for (int32_t i = 0; i < 8; i++) {
        const int32_t x = 18 + 29 * i;
        const int off = seq.mute >> i & 1u, held = perf.fx == (uint32_t)i + 1u;
        track_mark((uint32_t)i, x - 13, 95, 27, 21, C_HI);
        if (off)
            track_mark((uint32_t)i, x - 12, 96, 25, 19, C_BLACK);
        live_mid(x, 97, &FONT_S, TRACK_NAME[i], off ? C_GRAY : C_BLACK);
        cv_rect(x - 13, 118, 27, 25, held ? C_HI : C_LINE);
        live_mid(x, 118, &FONT_T, NAME[i][0], held ? C_BLACK : C_GRAY);
        live_mid(x, i == 6 ? 124 : i == 7 ? 130 : 129, i == 7 ? &FONT_T : &FONT_XS, NAME[i][1], held ? C_BLACK : C_WHITE);
    }
    perf_hot = perf_turned();
}

static void perf_footer(void)
{
    char m[64];
    for (int32_t i = 0; i < 4; i++) {
        const int32_t x = 30 + i * 60, v = perf.knob[i], a = i == 1 ? 24 : 0, b = v * 48 / 100;
        live_mid(x, 3, &FONT_T, perf_names[i], perf_hot >> i & 1u ? C_HI : C_GRAY);
        int_text(i == 1 ? v - 50 : v, m);
        live_mid(x, 14, &FONT_S, m, C_WHITE);
        cv_rect(x - 24, 33, 49, 3, C_LINE);
        cv_rect(x - 24 + (a < b ? a : b), 33, (a < b ? b - a : a - b) + 1, 3, C_HI);
    }
    if (band_message(m, 224)) {
        live_mid(120, 43, &FONT_T, m, C_HI);
        return;
    }
    cv_text(8, 42, &FONT_XS, "OCT-", C_WHITE);
    cv_text(12 + text_w(&FONT_XS, "OCT-"), 42, &FONT_XS, "DRUMS OUT", C_GRAY);
    cv_text(232 - text_w(&FONT_XS, "ALL IN"), 42, &FONT_XS, "ALL IN", C_GRAY);
    cv_text(228 - text_w(&FONT_XS, "ALL IN") - text_w(&FONT_XS, "OCT+"), 42, &FONT_XS, "OCT+", C_WHITE);
}
