/* SPDX-License-Identifier: MPL-2.0 */
static const char *const perf_names[] = {"MORPH", "FILTER", "SPACE", "HEAT"};

static void perf_label(unsigned dest, char *s)
{
    static const char *const tr[] = {"VOL", "SEND", "PAN", "TIMBRE", "MORPH", "DRIVE"};
    static const char *const fx[] = {"HALL", "TIME", "ECHO", "FEEDBACK", "DRIVE", "WARMTH", "BLEND", "DJ FILTER"};
    s[0] = 0;
    if (dest >= PF_HALL) { text_cat(s, fx[dest-PF_HALL]); return; }
    unsigned t = dest < PF_CUT ? dest % 8 : dest % 4;
    text_cat(s, TRACK_NAME[t]);
    text_cat(s, " ");
    text_cat(s, dest >= PF_RES ? "RES" : dest >= PF_CUT ? "CUTOFF" :
             t >= 4 && dest/8 == 3 ? "TONE" : t >= 4 && dest/8 == 4 ? "DECAY" : tr[dest/8]);
}

static void perf_reset(void)
{
    perf.on = perf.scene_on = 0;
    perf.knob[0] = perf.knob[2] = perf.knob[3] = 0;
    perf.knob[1] = 50;
    perf_publish();
}

static void perf_key(unsigned w)
{
    perf_bank_t *p = &set.performance;
    int store = ui.edit_down;
    if (store) ui.edit_used = 1;
    if (w < 2) {
        if (store) {
            for (unsigned i = 0; i < PF_DJ; ++i)
                p->scene[w][i] = (uint8_t)clamp_percent(perf_base(i));
            p->saved |= 1u << w;
            set_dirty = 1;
            perf_reset();
            app_say(w ? "SCENE B" : "SCENE A", "CAPTURED");
        } else if (p->saved == 3) {
            perf.on = perf.scene_on = 1;
            perf.knob[0] = w * 100;
            perf_publish();
            app_say("SCENE", w ? "B" : "A");
        } else app_say("EDIT + 1/2", "CAPTURE BOTH");
    } else if (w == 2) {
        if (store) perf_reset();
        else {
            perf.on ^= 1;
            perf_publish();
        }
        app_say("LIVE", perf.on ? "ON" : "BYPASS");
    } else if (w == 3) {
        active_page = active_page == PAGE_LIVE ? PAGE_MAP : PAGE_LIVE;
        page_said();
    } else if (w < 8) {
        unsigned i = w-4;
        char n[4];
        int_text(i+1, n);
        if (store) {
            p->mute[i] = (uint8_t)seq.mute;
            p->groups |= 1u << i;
            app_say("CAPTURE GROUP", n);
        } else if (p->groups & (1u << i)) {
            ui.solo = 0;
            set.mute = p->mute[i];
            mutes_apply();
            app_say("MUTE GROUP", n);
        } else { app_say("EMPTY", "EDIT + 5-8"); return; }
        set_dirty = 1;
    } else if (w < 16 && !store) {
        ui.solo = 0;
        mute_toggle(w-8);
    }
}

static void perf_turn(unsigned k, int e)
{
    char v[20];
    if (active_page == PAGE_LIVE) {
        perf.knob[k] = (uint8_t)clamp_percent(perf.knob[k]+e);
        perf.on = 1;
        if (!k) perf.scene_on = set.performance.saved == 3;
        perf_publish();
        int_text((int)perf.knob[k] - (k == 1 ? 50 : 0), v);
        int mapped = 0;
        for (unsigned j = 0; j < 4; ++j) mapped |= set.performance.route[0][j].depth;
        if (!k && !perf.scene_on && !mapped)
            app_say("EDIT + 1/2", "CAPTURE BOTH");
        else app_say(perf_names[k], v);
    } else {
        if (!k) perf.macro = (uint8_t)clamp(perf.macro+e, 0, 3);
        if (k == 1) perf.slot = (uint8_t)clamp(perf.slot+e, 0, 3);
        perf_route_t *r = &set.performance.route[perf.macro][perf.slot];
        if (k >= 2) {
            if (k == 2) r->dest = (uint8_t)clamp(r->dest+e, 0, PERF_N-1);
            else r->depth = (int8_t)clamp(r->depth+e, -100, 100);
            perf_publish();
            set_dirty = 1;
        }
        if (k == 2) perf_label(r->dest, v);
        else int_text(!k ? perf.macro+1 : k == 1 ? perf.slot+1 : r->depth, v);
        app_say(!k ? "MACRO" : k == 1 ? "SLOT" : k == 2 ? "TARGET" : "DEPTH", v);
    }
}
