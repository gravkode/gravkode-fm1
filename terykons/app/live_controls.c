/* SPDX-License-Identifier: MPL-2.0 */
/* LIVE's keys and knobs. It is called from any page by holding FX, for as long as FX is held: a key, a knob or OCT-/+
 * pressed meanwhile brings it at once. FX and HOME (or HOME and SEL) leave it open; HOME goes away from it. */
#define LIVE_MS 180u                         /* FX held this long: LIVE; let go sooner, untouched: FX's own pages */
static const char *const perf_names[4] = {"CUT", "FILTER", "SPACE", "HEAT"};
static const char *const perf_fx_names[CUTS] = {"", "CUT 1", "CUT 2", "CUT 3", "CUT 4", "LOOP 1/8", "LOOP 1/16", "REVERSE", "TAPE STOP"};

static void perf_said(const char *a, const char *b)   /* to a screen reader alone: the page shows it, large */
{
    char t[24];
    if (!ann_on())
        return;
    t[0] = 0;
    text_cat(t, a);
    text_cat(t, b);
    ann_say(t, 0, ANN_NOW);
}

static int live_calls(void) { return ui.page_down == B_FX + 1u; }   /* FX held */

static void live_call(void)
{
    ui.page_moved |= live_calls();           /* (FX let go: not a tap) */
    if (active_page == PAGE_LIVE)
        return;
    ui.perf_from = active_page;
    ui.perf_held = 1;
    ui.patterns_until = ui.tracks_until = ui.splash_until = 0;
    active_page = PAGE_LIVE;
    page_said();
}

static void live_leave(void)                 /* back to the page it was called from (another opened meanwhile: that one) */
{
    if (ui.perf_held && active_page == PAGE_LIVE) {
        if (IS_SOUND_PAGE(ui.perf_from))     /* (the track's own: it may be another track now) */
            sound_activate(ui.sound_page[track_sel]);
        else
            active_page = ui.perf_from;
        page_said();
    }
    ui.perf_held = 0;
    ui.redraw = 1;
}

static void live_follow(uint32_t now)        /* every frame: FX held long enough */
{
    if (live_calls() && !ui.page_moved && now - ui.fx_at >= LIVE_MS)
        live_call();
}

static float live_pos(void);                 /* (live_view.c) */

static void perf_effect(uint32_t fx)         /* CUT_NONE: none */
{
    if (fx) {
        perf.from = live_pos();
        perf.fx_at = plat_ms();
        perf_said(perf_fx_names[fx], "");
    }
    perf.fx = (uint8_t)fx;
    ui.redraw = 1;
}

/* white 1..8 a track muted, black 1..8 soloed (the mixer's); white 9..16 an effect while the key is held, the last one
 * pressed if several are */
static void perf_key(int w, int b)
{
    if (w >= 8) {
        perf.held |= (uint8_t)(1u << (w - 8));
        perf_effect((uint32_t)w - 7u);
    } else if (w >= 0)
        mute_toggle((uint32_t)w);
    else if (b >= 0 && b < (int)SYNTH_TRACKS)
        solo_toggle((uint32_t)b);
}

static void perf_unkey(int w)                /* let go, on whatever page by then */
{
    if (w < 8)
        return;
    perf.held &= (uint8_t)~(1u << (w - 8));
    if (perf.fx == (uint32_t)w - 7u)
        perf_effect(perf.held ? 1u + (uint32_t)__builtin_ctz(perf.held) : CUT_NONE);
}

static void perf_reset(void)
{
    perf.knob[0] = perf.knob[1] = 50;
    perf.knob[2] = perf.knob[3] = 0;
    perf_publish();
}

static void perf_oct(int32_t e)              /* OCT-: the drums out. OCT+: every track in, the knobs at rest */
{
    ui.solo = 0;
    set.mute = e < 0 ? set.mute | 0xF0u : 0u;
    set_dirty = 1;
    mutes_apply();
    if (e > 0)
        perf_reset();
    app_say(e < 0 ? "DRUMS" : "ALL", e < 0 ? "OUT" : "IN");
    ui.redraw = 1;
}

static void perf_turn(uint32_t k, int32_t e)
{
    char t[12] = " ";
    perf.knob[k] = (uint8_t)clamp_percent(perf.knob[k] + e);
    perf_publish();
    int_text((int32_t)perf.knob[k] - (k == 1u ? 50 : 0), t + 1);
    perf_said(perf_names[k], t);
    ui.redraw = 1;
}
