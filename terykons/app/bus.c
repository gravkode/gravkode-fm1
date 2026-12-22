/* SPDX-License-Identifier: MPL-2.0
 * (1.4) The master bus's knobs (dsp/bus.h), FX's GLUE and EQ, (1.7) MASTER's GAIN: the song's, as MASTER's. Their pages: bus_page.c */
static void tenths_text(int32_t v, char *t)
{
    int_text(v / 10, t);
    text_num(t, ".", v % 10);
}

/* (1.4) a master bus knob's value, as the screen gives it */
static void bus_text(uint32_t k, uint32_t v, char *t)
{
    t[0] = 0;
    if (k == BUS_GLUE && !v)
        text_cat(t, "OFF");
    else if (k == BUS_RELEASE && v >= BUS_AUTO)
        text_cat(t, "AUTO");
    else if (k == BUS_GLUE || k == BUS_MIX) {
        int_text((int32_t)v, t);
        if (k == BUS_MIX) text_cat(t, "%");
    } else if (k == BUS_FREQ) {              /* 200 HZ .. 5.0 KHZ */
        const int32_t hz = (int32_t)(grav_bus_freq(v) + 0.5f);
        if (hz < 995)
            int_text((hz + 5) / 10 * 10, t);
        else
            tenths_text((hz + 50) / 100, t);
        text_cat(t, hz < 995 ? " HZ" : " KHZ");
    } else if (k >= BUS_LOW) {               /* -12 .. +12 DB, a half each; GAIN from 0 */
        const int32_t half = (int32_t)v - (k == BUS_GAIN ? 0 : (int32_t)BUS_FLAT), a = half < 0 ? -half : half;
        if (half) text_cat(t, half < 0 ? "-" : "+");
        int_text(a / 2, t + (half ? 1 : 0));
        if (a & 1) text_cat(t, ".5");
        text_cat(t, " DB");
    } else {                                 /* ms; a second and more in s */
        const float ms = k == BUS_ATTACK ? grav_bus_attack(v) : grav_bus_release(v);
        if (ms >= 995.0f)
            tenths_text((int32_t)(ms * 0.01f + 0.5f), t);
        else if (ms < 9.95f)
            tenths_text((int32_t)(ms * 10.0f + 0.5f), t);
        else
            int_text(ms < 100.0f ? (int32_t)(ms + 0.5f) : (int32_t)(ms * 0.1f + 0.5f) * 10, t);
        text_cat(t, ms >= 995.0f ? " S" : " MS");
    }
}

/* (1.4) GLUE's and EQ's K1..K4; a band turned on to 0 DB rests there while it turns on, as the mixer's FILTER at OFF */
static void bus_turn(uint32_t index, int32_t e)
{
    static uint32_t flat_at[3];
    const uint32_t k = bus_index(active_page, index), ms = plat_ms() | 1u;
    const int32_t was = bus_knob[k], flat = (int32_t)BUS_FLAT;
    int32_t now = clamp(was + e, 0, (int32_t)bus_max(k));
    if (k >= BUS_LOW && k <= BUS_HIGH) {
        uint32_t *at = &flat_at[k - BUS_LOW];
        if (was == flat && *at && ms - *at < MIX_FLT_REST) {
            *at = ms;
            return;
        }
        if (was != flat && (was < flat) != (now < flat))
            now = flat;
        *at = now == flat && was != flat ? ms : 0u;
    }
    if (now != was) {
        bus_knob[k] = (uint8_t)now;
        set_dirty = 1;
    }
    char t[12];
    bus_text(k, (uint32_t)now, t);
    app_say(PARAM_NAME[active_page][index], t);
}
