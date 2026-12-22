/* SPDX-License-Identifier: MPL-2.0 */
static const char *const perf_names[] = {"MORPH", "FILTER", "SPACE", "HEAT"};

static void perf_label(unsigned dest, char *s)
{
    static const char *const tr[] = {"VOL", "SEND", "PAN", "TIMBRE", "MORPH", "DRIVE"};
    static const char *const fx[] = {"HALL", "TIME", "ECHO", "FEEDBACK", "DRIVE", "WARMTH", "MIX", "DJ FILTER"};
    s[0] = 0;
    if (dest >= PF_HALL) { text_cat(s, fx[dest-PF_HALL]); return; }
    unsigned t = dest < PF_CUT ? dest % 8 : dest % 4;
    text_cat(s, TRACK_NAME[t]);
    text_cat(s, " ");
    text_cat(s, dest >= PF_RES ? "RES" : dest >= PF_CUT ? "CUTOFF" :
             t >= 4 && dest/8 == 3 ? "TONE" : t >= 4 && dest/8 == 4 ? "DECAY" : tr[dest/8]);
}

/* The factory LIVE sets (1.7): one for each demo, terykons/music/live.json: what the scenes A and B change, the macros,
 * the mute groups. EDIT + white keys 9..14. The scenes are offsets from what is under the hands, so that a set goes with
 * a demo that was changed too. The user's own scenes and macros are never replaced at the first press: it asks; and
 * EDIT + white key 16 brings back what was there, until the power goes off. */
#define CONFIRM_LIVE 0x90u                   /* ui.confirm: a set asked for, + which */
static perf_bank_t perf_kept;                /* (perf_kept_on: performance.c) */
static uint32_t perf_is;                     /* the sum of the factory set loaded last: while the one in use has it, nobody
                                              * touched it, whichever way it came (EDIT + 16 twice, settings brought in) */

static int perf_factory(void)
{
    return bank_crc32(&set.performance, sizeof set.performance, 0) == perf_is;
}

static void perf_reset(void);

static void perf_set_load(uint32_t d)
{
    const uint8_t *z = FACTORY_LIVE;
    perf_bank_t *const p = &set.performance;
    for (uint32_t i = 0; i < d; i++) {       /* (the sets before it) */
        z += 1u + 3u * z[0];
        z += 1u + 2u * z[0] + 4u;
    }
    memset(p, 0, sizeof *p);
    for (unsigned i = 0; i < PF_DJ; ++i)
        p->scene[0][i] = p->scene[1][i] = (uint8_t)clamp_percent(perf_base(i));
    for (uint32_t n = *z++; n; n--, z += 3)
        for (uint32_t s = 0; s < 2u; s++)
            p->scene[s][z[0]] = (uint8_t)clamp_percent(p->scene[s][z[0]] + (int8_t)z[1u + s]);
    uint8_t at[4] = {0};
    for (uint32_t n = *z++; n; n--, z += 2) {
        const uint32_t k = z[0] >> 6;
        p->route[k][at[k]++ & 3u] = (perf_route_t){z[0] & 63u, (int8_t)z[1]};
    }
    memcpy(p->mute, z, 4);
    p->saved = 3;
    p->groups = 15;
}

/* EDIT + white key 9..14: d, the demo's */
static void perf_set_key(uint32_t d)
{
    perf_bank_t fresh;
    perf_defaults(&fresh);
    const int yours = !perf_factory() && memcmp(&fresh, &set.performance, sizeof fresh) != 0;
    if (yours && ui.confirm != CONFIRM_LIVE + d) {
        ui.confirm = (uint8_t)(CONFIRM_LIVE + d);
        app_say("OVER YOUR SCENES?", "KEY AGAIN");
        return;
    }
    ui.confirm = 0;
    /* (a factory set turned by hand, asked about just now, never takes the place of the user's own kept) */
    const int own_kept = perf_kept_on && !perf_kept_ready && memcmp(&fresh, &perf_kept, sizeof fresh) != 0;
    if (!perf_factory() && !(perf_ready && own_kept)) {
        perf_kept = set.performance;
        perf_kept_on = 1;
        perf_kept_ready = perf_ready;
    }
    perf_set_load(d);
    perf_ready = 1;
    perf_is = bank_crc32(&set.performance, sizeof set.performance, 0);
    set_dirty = 1;
    perf_reset();
    app_say("LIVE SET", DEMO_NAME[d]);
}

/* EDIT + white key 16: what a factory set took the place of, back; and again, the set */
static void perf_set_back(void)
{
    if (!perf_kept_on) {
        app_say("LIVE SET", "NONE BEFORE");
        return;
    }
    const perf_bank_t p = set.performance;
    set.performance = perf_kept;
    perf_kept = p;
    const uint8_t ready = perf_ready;
    perf_ready = perf_kept_ready;
    perf_kept_ready = ready;
    set_dirty = 1;
    perf_reset();
    app_say("LIVE SET", "AS BEFORE");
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
    if (!store || w < 8) ui.confirm = 0;     /* (1.7: a set asked for, then another key: not done) */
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
        app_say("LIVE", store ? "RESET" : perf.on ? "ON" : "BYPASS");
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
    } else if (store) {
        if (w - 8 < DEMOS) perf_set_key(w - 8);
        else if (w == 15) perf_set_back();
    } else if (w < 16) {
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
