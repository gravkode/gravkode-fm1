/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GLO's pages turned: VOICES, VELOCITY, METRONOME; SCREEN's THEME, SKY, SHOW; USB; MIDI's channels, IN and CLOCK.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* GLO's knobs: K1 VOICES (OFF, MONO, 2, 3, 4), K2 VELOCITY (right: on, the keys' own; left: off, fixed), K3
 * METRONOME (OFF, REC, COUNT) */
static const char *const METRO_NAME[3] = {"REC", "OFF", "COUNT"};

/* GLO's SCREEN, K1 THEME: the palettes (device/gfx.c) in the knob's order, the app's own first (0.47: AMBER
 * MONO; TEAL until 0.46, AMBER MONO last) */
static const uint8_t THEME_ORDER[] = {APP_MONO_PALETTE, 6, 1, 2, 7, 0, 9, 5, 8, 3, 4};
#define THEMES (sizeof THEME_ORDER / sizeof THEME_ORDER[0])
_Static_assert(THEMES == NPALETTES, "every palette on the knob");

static uint32_t theme_palette(void)          /* the palette shown: the one chosen, or the app's */
{
    return set.theme && set.theme <= NPALETTES ? set.theme - 1u : APP_PALETTE;
}

/* THEME AMBER MONO: every pixel's brightness on a ramp of one hue (near black, the hue, near white), an S-curve
 * for contrast; the screen's last step before it goes out (app_blit_filter, device/gfx.c) */
static uint16_t mono_lut[256] PLAT_POOL;     /* a brightness's colour, byte-swapped as the canvas holds it (1.10: in the
                                              * pool, as own.c's pown) */
static uint8_t mono_on;

static void mono_set(void)                   /* after the palette changed */
{
    mono_on = theme_palette() == APP_MONO_PALETTE;
    if (!mono_on || mono_lut[255])
        return;
    static const float HUE[3] = {255.0f, 176.0f, 40.0f};
    for (uint32_t i = 0; i < 256u; i++) {
        float l = fm_clampf(((float)i / 255.0f - 0.03f) * 1.15f, 0.0f, 1.0f);
        l = l * 0.35f + l * l * (3.0f - 2.0f * l) * 0.65f;
        int32_t c[3];
        for (uint32_t k = 0; k < 3u; k++) {
            const float dark = HUE[k] * 0.07f + 2.0f, light = HUE[k] + (255.0f - HUE[k]) * 0.82f;
            c[k] = (int32_t)(l < 0.5f ? dark + (HUE[k] - dark) * l * 2.0f : HUE[k] + (light - HUE[k]) * (l - 0.5f) * 2.0f);
        }
        mono_lut[i] = swap16(RGB(c[0], c[1], c[2]));
    }
}

void app_blit_filter(uint16_t *px, uint32_t n)
{
    if (!mono_on)
        return;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t c = swap16(px[i]);
        const uint32_t l = ((c >> 11) * 616u + ((c >> 5) & 63u) * 600u + (c & 31u) * 232u) >> 8;   /* (0.299, 0.587,
                                                                                         * 0.114 of 0..255) */
        px[i] = mono_lut[l > 255u ? 255u : l];
    }
}

static uint32_t theme_at(void)               /* its place on the knob */
{
    for (uint32_t i = 0; i < THEMES; i++)
        if (THEME_ORDER[i] == theme_palette())
            return i;
    return 0;
}

static void sky_turn(int32_t e)              /* SCREEN's K2: DAY, NIGHT, left to right (0.46: OFF gone) */
{
    const uint8_t sky = e > 0 ? SKY_NIGHT : SKY_DAY;
    if (sky != set.sky) {
        set.sky = sky;
        set_dirty = 1;
    }
    app_say("SKY", SKY_NAME[set.sky]);
}

/* SCREEN's K3: SHOW, OFF to 2 MIN, a step a turn */
static void show_turn(int32_t e)
{
    const uint8_t v = (uint8_t)clamp((int32_t)set.show + (e > 0 ? 1 : -1), SHOW_OFF, SHOW_N - 1);
    if (v != set.show) {
        set.show = v;
        set_dirty = 1;
    }
    app_say("SHOW", SHOW_NAME[set.show]);
}

/* the show ends (a button, a knob, or the sequencer stopped): the page again, the screen cleared first */
static void show_end(void)
{
    ui.show = 0;
    ui.show_clear = 1;
    ui.redraw = 1;
}

static void theme_turn(int32_t e)
{
    const uint32_t at = (uint32_t)clamp((int32_t)theme_at() + (e > 0 ? 1 : -1), 0, (int32_t)THEMES - 1);
    if (THEME_ORDER[at] != theme_palette()) {
        set.theme = (uint8_t)(THEME_ORDER[at] + 1u);
        set_dirty = 1;
        palette_set(theme_palette());        /* (every colour the screen draws comes from it: the whole screen anew) */
        mono_set();
        ui.redraw = 1;
    }
    app_say("THEME", PALETTES[theme_palette()].name);
}

static void glo_turn(uint32_t index, int32_t e)
{
    if (index == 0u) {
        voices_turn(e);
    } else if (index == 1u) {
        uint8_t off = e < 0;
        if (off != set.velocity_off) {
            set.velocity_off = off;
            set_dirty = 1;
        }
        app_say("VELOCITY", set.velocity_off ? "OFF" : "ON");
    } else {                                 /* METRONOME: OFF, REC (clicks while recording live), COUNT (and a count-in) */
        static const uint8_t ORDER[3] = {METRO_OFF, METRO_REC, METRO_COUNT};
        const int32_t at = set.metro == METRO_OFF ? 0 : set.metro == METRO_REC ? 1 : 2;
        const uint8_t m = ORDER[clamp(at + (e > 0 ? 1 : -1), 0, 2)];
        if (m != set.metro) {
            set.metro = m;
            set_dirty = 1;
        }
        app_say("METRONOME", METRO_NAME[set.metro]);
    }
}

/* GLO's USB: 0.42..0.44's K1 AUDIO (STEREO or MULTI) gone in 0.45: the FM-1 is always the ten channels (the mix
 * on 1-2, each track on 3..10, dry; the computer's sound through the FM-1 as ever). The page shows them; no knob */

static void channel_text(uint32_t c, char *t)   /* a track's MIDI channel: 1..16, or OFF */
{
    t[0] = 0;
    if (c)
        int_text((int32_t)c, t);
    else
        text_cat(t, "OFF");
}

/* GLO's MIDI: K1 the selected track's CHANNEL (OFF, 1..16), K2 IN (SELECTED, CHANNELS), K3 CLOCK (OFF, IN, OUT,
 * IN+OUT). CLOCK OUT off while the song plays by its own: a stop sent; CLOCK IN off while it follows one: stopped */
static void midi_turn(uint32_t index, int32_t e)
{
    char a[24], t[8];
    if (index == 0u) {
        const uint8_t c = (uint8_t)clamp((int32_t)set.midi_ch[track_sel] + e, 0, 16);
        if (c != set.midi_ch[track_sel]) {
            set.midi_ch[track_sel] = c;
            set_dirty = 1;
        }
        a[0] = 0;
        text_cat(a, TRACK_NAME[track_sel]);
        text_cat(a, " CHANNEL");
        channel_text(c, t);
        app_say(a, t);
    } else if (index == 1u) {
        const uint8_t in = e > 0 ? MIDI_IN_CHANNELS : MIDI_IN_SELECTED;
        if (in != set.midi_in) {
            set.midi_in = in;
            set_dirty = 1;
        }
        app_say("MIDI IN", MIDI_IN_NAME[set.midi_in]);
    } else {
        const int out = clock_out(), in = clock_in();
        const uint8_t m = (uint8_t)clamp((int32_t)set.midi_clock + (e > 0 ? 1 : -1), CLOCK_OFF, CLOCK_BOTH);
        if (m != set.midi_clock) {
            set.midi_clock = m;
            set_dirty = 1;
        }
        if (out && !clock_out() && seq.playing && !seq.ext)
            plat_midi_send(0x0Fu | 0xFCu << 8, MIDI_OUT);
        if (in && !clock_in() && seq.ext)
            seq.want = SEQ_WANT_STOP;
        app_say("CLOCK", CLOCK_NAME[set.midi_clock]);
    }
}
