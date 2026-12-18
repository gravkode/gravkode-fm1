/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The icons' clock; a track's icon (ui/icons.c) from its knobs and notes, drawn in a box, and the live area redrawn
 * alone.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static float icon_time(void) { return (float)(plat_ms() % 600000u) * 0.001f; }   /* (10 minutes round: precise) */

/* a track's icon: its engine's knobs (a drum's TONE, DECAY, SHAPE's first), its notes' strike (a held one keeps
 * some) */
static void icon_fill(uint32_t t, icon_t *ic)
{
    const uint32_t now = plat_ms();
    const int drum = SYNTH_IS_DRUM(t);
    uint32_t strikes = 0;
    int held = 0;
    for (uint32_t v = 0; v < SYNTH_VOICES_MAX; v++)
        if (synth.voice_track[v] == t) {
            strikes += synth.voice[v].strikes;
            held |= synth.voice[v].gate;
        }
    if (strikes != ui.icon_strikes[t]) {
        ui.icon_strikes[t] = strikes;
        ui.icon_hit_at[t] = now;
    }
    const step_sound_t *o = t == track_sel ? sound_shown() : 0;   /* (0.51: a step's held, its) */
    for (uint32_t i = 0; i < 3u; i++)
        ic->k[i] = (float)(drum && i == 2u ? (o ? o->shape[0] : drum_shape[t - SYNTH_S_TRACKS][0])
                                           : (o ? o->osc[i] : osc_params[t][i])) * 0.01f;
    ic->hit = fm_expf(-(float)(now - ui.icon_hit_at[t]) / (drum ? 60.0f + 700.0f * ic->k[1] * ic->k[1] : 500.0f));
    if (held && !drum && ic->hit < 0.6f)
        ic->hit = 0.6f;
    ic->t = icon_time();
}

static void icon_box(uint32_t t, int32_t x, int32_t y, int32_t w, int32_t h, int small)   /* a track's icon there */
{
    icon_t ic;
    ic.x = x;
    ic.y = y;
    ic.w = w;
    ic.h = h;
    ic.small = small;
    icon_fill(t, &ic);
    icon_draw(t == track_sel ? engine_shown() : *track_engine(t), &ic);
}

static void live_area(int32_t x, int32_t y, int32_t w, int32_t h)   /* the selected track's icon there, alive */
{
    icon_box(track_sel, x, y, w, h, 0);
    ui.live_x = x;
    ui.live_y = y;
    ui.live_w = w;
    ui.live_h = h;
}

/* the live area alone, between the screen's redraws: ~30 frames a second (10 while the sound is busy), its icon
 * drawn into a canvas of its size and sent alone (a 98 x 54 icon: 10 KB, under 2 ms out) */
static void draw_live(void)
{
    icon_t ic;
    cv_begin((uint32_t)ui.live_w, (uint32_t)ui.live_h, C_BLACK);
    ic.x = 0;
    ic.y = 0;
    ic.w = ui.live_w;
    ic.h = ui.live_h;
    ic.small = 0;
    icon_fill(track_sel, &ic);
    icon_draw(engine_shown(), &ic);
    cv_blit((uint32_t)ui.live_x, 36u + (uint32_t)ui.live_y);
}
