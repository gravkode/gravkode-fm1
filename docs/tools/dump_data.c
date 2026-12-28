/* SPDX-License-Identifier: MPL-2.0
 * docs/tools/dump_data.c: the firmware's own tables and knobs, read out for the manual (dump_data.py builds and runs it).
 *
 * dump_data.py puts this file after the simulator (base/host/plat_host.c, its main renamed), in one C unit with it. The
 * simulator includes the whole app, so every static table and function of the app can be called here. Nothing is
 * described by hand: a page is reached by tapping its button, a knob is turned with the app's own encoder_turn() to
 * both its ends, and what it shows is what knob_get() and app_say() give.
 *
 * Output: one JSON object a line, on the file named by argv[1]. Every knob is tried in a child process (fork), so each
 * one starts from the same clean FM-1: no settings saved, no demos, empty patterns. */
#include <sys/wait.h>
extern pid_t fork(void);                     /* (not unistd.h: its link() is a name of the app's) */
extern void _exit(int);

static FILE *dd;

static void dd_s(const char *s)              /* a JSON string */
{
    fputc('"', dd);
    for (; s && *s; s++) {
        const unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\')
            fprintf(dd, "\\%c", c);
        else if (c < 32u)
            fprintf(dd, "\\u%04x", c);
        else
            fputc(c, dd);
    }
    fputc('"', dd);
}
static void dd_ks(const char *k, const char *s) { fprintf(dd, ",\"%s\":", k); if (s) dd_s(s); else fputs("null", dd); }
static void dd_ki(const char *k, long v) { fprintf(dd, ",\"%s\":%ld", k, v); }
static void dd_kb(const char *k, const uint8_t *b, uint32_t n)
{
    fprintf(dd, ",\"%s\":[", k);
    for (uint32_t i = 0; i < n; i++)
        fprintf(dd, "%s%u", i ? "," : "", b[i]);
    fputc(']', dd);
}
static void dd_rec(const char *r) { fprintf(dd, "{\"rec\":\"%s\"", r); }
static void dd_end(void) { fputs("}\n", dd); }

/* ---- the panel, as a script's hands (plat_host.c tap, press) */
static void dd_press(uint32_t b) { held_btn |= 1u << b; run_ms(40); }
static void dd_release(uint32_t b) { held_btn &= ~(1u << b); run_ms(40); }
static void dd_tap(uint32_t b) { dd_press(b); dd_release(b); }

static int dd_child(void)                    /* 1 in the child; the parent waits for it, and stops if it fails */
{
    int st;
    fflush(dd);
    fflush(stdout);
    const pid_t p = fork();
    if (p < 0) { perror("fork"); exit(2); }
    if (!p)
        return 1;
    if (waitpid(p, &st, 0) != p || !WIFEXITED(st) || WEXITSTATUS(st)) {
        fprintf(stderr, "dump_data: a probe failed (status %d)\n", st);
        exit(2);
    }
    return 0;
}
static void dd_done(void) { fflush(dd); _exit(0); }

/* ---- names of enumerations the firmware keeps as numbers. A new one without its name here stops the dump */
static const char *const LOCK_ID[] = {
    [SEQ_LK_OSC0] = "OSC0", [SEQ_LK_OSC1] = "OSC1", [SEQ_LK_OSC2] = "OSC2", [SEQ_LK_TUNE] = "TUNE",
    [SEQ_LK_SHAPE0] = "SHAPE0", [SEQ_LK_SHAPE1] = "SHAPE1", [SEQ_LK_SHAPE2] = "SHAPE2", [SEQ_LK_VOL] = "VOL",
    [SEQ_LK_SEND] = "SEND", [SEQ_LK_ATTACK] = "ATTACK", [SEQ_LK_DECAY] = "DECAY", [SEQ_LK_RELEASE] = "RELEASE",
    [SEQ_LK_LFO_RATE] = "LFO_RATE", [SEQ_LK_LFO_DEPTH] = "LFO_DEPTH", [SEQ_LK_SOUND] = "SOUND",
    [SEQ_LK_CUTOFF] = "CUTOFF", [SEQ_LK_RESONANCE] = "RESONANCE", [SEQ_LK_FLT_TYPE] = "FLT_TYPE",
    [SEQ_LK_ENV_AMT] = "ENV_AMT", [SEQ_LK_KEY_TRACK] = "KEY_TRACK", [SEQ_LK_PAN] = "PAN", [SEQ_LK_MIX_FLT] = "MIX_FLT",
    [SEQ_LK_MIX_RES] = "MIX_RES", [SEQ_LK_SUSTAIN] = "SUSTAIN", [SEQ_LK_CURVE] = "CURVE", [SEQ_LK_RANGE] = "RANGE",
    [SEQ_LK_CLICK] = "CLICK", [SEQ_LK_COLOR] = "COLOR", [SEQ_LK_VEL] = "VEL", [SEQ_LK_COND] = "COND",
    [SEQ_LK_SLIDE] = "SLIDE"};
_Static_assert(sizeof LOCK_ID / sizeof LOCK_ID[0] == SEQ_LK_PARAMS, "a name for every lock");

#define E(x) [GRAV_ENGINE_##x] = "GRAV_ENGINE_" #x
static const char *const ENGINE_ID[] = {
    E(WAVESHAPING), E(FM), E(VIRTUAL_ANALOG), E(MODAL), E(GRAIN), E(ADDITIVE), E(WAVETABLE), E(CHORDS), E(SPEECH), E(SWARM),
    E(NOISE), E(PARTICLE), E(STRING), E(BASS_DRUM), E(SNARE_DRUM), E(HI_HAT), E(VA_VCF), E(PHASE_DISTORTION), E(SIX_OP_1),
    E(SIX_OP_2), E(SIX_OP_3), E(WAVE_TERRAIN), E(STRING_MACHINE), E(CHIPTUNE), E(SYN_KICK), E(SYN_SNARE), E(RING_HAT)};
#undef E
_Static_assert(sizeof ENGINE_ID / sizeof ENGINE_ID[0] == GRAV_ENGINE_ALL, "a name for every engine");

#define P(x) [PAGE_##x] = "PAGE_" #x
static const char *const PAGE_ID[] = {
    P(OSC), P(MOD), P(ENV), P(GLO), P(FX_HALL), P(FX_TAPE), P(FX_ECHO), P(DEBUG), P(HOME), P(SHAPE), P(SOUND), P(OUTPUT),
    P(SCREEN), P(MIXER), P(ARP), P(ARP_2), P(TEMPO), P(MIDI), P(USB), P(PAN), P(FILTER), P(FLT_MOD), P(MIX_FLT), P(DEMOS),
    P(ENV_2), P(CLICK), P(BLE), P(MASTER), P(SC), P(SC_TIME), P(CHARACTER), P(SUB), P(UNISON), P(LIVE), P(MAP), P(RANDOM),
    P(PATTERN), P(GLUE), P(EQ), P(SONG), P(LINK), P(BT_AUDIO), P(EUCLID), P(KEYS)};
#undef P
_Static_assert(sizeof PAGE_ID / sizeof PAGE_ID[0] == PAGE_N, "a name for every page");

static const char *const KIND_ID[] = {"GC_AUTO", "GC_BOOL", "GC_SIGNED", "GC_STEP", "GC_FM", "GC_FM_BOOL", "GC_FM_SIGNED",
                                      "GC_FM_BIT"};

/* ---- what a turn changed: everything a knob can write, copied before and after */
typedef struct {
    own_snd_t snd[SYNTH_TRACKS];
    own_rec_t mix;
    uint8_t voices[SYNTH_S_TRACKS], fx[FX_N + 1u], color[3];
    uint8_t bus[BUS_COUNT];
    seq_pattern_t pat;
    uint16_t bpm;
    uint8_t own;
    song_t song;
    perf_bank_t map;
    uint8_t live[4];
    uint8_t link[sizeof link.r];
    settings_t set;
    uint8_t rnd[4], eu[4], cursor[4];
} dd_snap_t;

static void dd_snap(dd_snap_t *s)
{
    memset(s, 0, sizeof *s);
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        pown_snd_get(t, &s->snd[t]);
        pown_mix_get(&s->mix, t);
    }
    memcpy(s->voices, set.trk_voices, sizeof s->voices);
    for (uint32_t i = 0; i < FX_N; i++)
        s->fx[i] = (uint8_t)fx_params[i];
    s->fx[FX_N] = (uint8_t)fx_quality;
    for (uint32_t i = 0; i < 3u; i++)
        s->color[i] = (uint8_t)master_color[i];
    for (uint32_t i = 0; i < BUS_COUNT; i++)
        s->bus[i] = bus_knob[i];
    s->pat = seq.pat;
    s->bpm = seq.bpm;
    s->own = (uint8_t)parts_own();
    s->song = song.s;
    s->map = set.performance;
    memcpy(s->live, perf.knob, sizeof s->live);
    memcpy(s->link, &link.r, sizeof s->link);
    s->set = set;
    memset(&s->set.controls, 0, sizeof s->set.controls);
    memcpy(s->rnd, rnd.amount, 3);
    s->rnd[3] = rnd.roll;
    memcpy(s->eu, rnd.eu, 4);
    s->cursor[0] = (uint8_t)song.at;
    s->cursor[1] = perf.macro;
    s->cursor[2] = perf.slot;
    s->cursor[3] = ui.fm_op[track_sel];
}

/* where it is kept, in PATTERN's own words: a pattern has its own SOUND, MIXER, EFFECT and TEMPO, or the song's */
static const char *dd_scope(const dd_snap_t *a, const dd_snap_t *b)
{
    if (memcmp(a->rnd, b->rnd, sizeof a->rnd) || memcmp(a->eu, b->eu, sizeof a->eu)) return "random";   /* (its amounts; they write the pattern's steps) */
    if (a->own != b->own) return "pattern_parts";
    if (memcmp(a->snd, b->snd, sizeof a->snd)) return "track_sound";
    if (memcmp(a->voices, b->voices, sizeof a->voices)) return "track_voices";
    if (memcmp(&a->mix, &b->mix, sizeof a->mix)) return "mixer";
    if (memcmp(a->fx, b->fx, sizeof a->fx)) return "effect";
    if (memcmp(a->color, b->color, sizeof a->color) || memcmp(a->bus, b->bus, sizeof a->bus)) return "master";
    if (a->bpm != b->bpm) return "tempo";
    if (memcmp(&a->pat, &b->pat, sizeof a->pat)) return "pattern";
    if (memcmp(&a->song, &b->song, sizeof a->song)) return "song";
    if (memcmp(&a->map, &b->map, sizeof a->map)) return "live_map";
    if (memcmp(a->live, b->live, sizeof a->live)) return "live";
    if (memcmp(a->link, b->link, sizeof a->link)) return "link_settings";
    if (memcmp(&a->set, &b->set, sizeof a->set)) return "global_settings";
    if (memcmp(a->cursor, b->cursor, sizeof a->cursor)) return "cursor";   /* (which one the other knobs are of) */
    return "none";
}

/* ---- a knob, to both its ends */
typedef struct { char value[24], said[24], label[24]; int32_t frac; const char *name; const char *hint; uint8_t centred; } dd_val_t;
#define DD_MOST 900
static dd_val_t dd_up[DD_MOST];
static int dd_index;                         /* K1..K4: 0..3; -1 another encoder (dd_enc) */
static uint32_t dd_enc;

static void dd_read(dd_val_t *v)
{
    knob_t k = {.name = "", .hint = "", .frac = KNOB_NONE};
    memset(v, 0, sizeof *v);
    if (dd_index >= 0 && !IS_PERF(active_page) && active_page != PAGE_DEBUG)
        knob_get((uint32_t)dd_index, &k);
    snprintf(v->value, sizeof v->value, "%s", k.value);
    snprintf(v->label, sizeof v->label, "%s", ui.msg[0]);
    snprintf(v->said, sizeof v->said, "%s", ui.msg[1]);
    v->frac = k.frac;
    v->name = k.name;
    v->hint = k.hint;
    v->centred = k.centred;
}

/* the pages whose knobs are not dials (PARAM_NAME, knob_get): what they stand at, said as their own turn says it */
static const char *dd_stands(uint32_t i)
{
    static char t[24];
    t[0] = 0;
    if (active_page == PAGE_BLE)
        text_cat(t, set.ble == BLE_SET_ON ? "ON" : "OFF");
    else if (active_page == PAGE_LINK)
        text_cat(t, !i ? (link.r.on ? "ON" : "OFF") : link.r.net == NET_CABLE ? "USB CABLE" :
                    link.r.net == NET_OWN ? "OWN WI-FI" : "WI-FI");
    else if (active_page == PAGE_LIVE)
        int_text((int)perf.knob[i] - (i == 1u ? 50 : 0), t);
    else if (active_page == PAGE_MAP) {
        const perf_route_t *r = &set.performance.route[perf.macro][perf.slot];
        if (i == 2u)
            perf_label(r->dest, t);
        else
            int_text(!i ? perf.macro + 1 : i == 1u ? perf.slot + 1 : r->depth, t);
    } else if (active_page == PAGE_DEBUG)
        text_cat(t, !i ? (grav_dual_core ? "2" : "1") : i == 2u ? (set.cpu ? "396 MHZ" : "360 MHZ") : "");
    return t;
}
static void dd_turn(int e)
{
    now_ms += 400u;                          /* (a knob at rest at its centre lets go after 300 ms: MIX_FLT_REST) */
    encoder_turn(dd_enc, e);
}
static int dd_same(const dd_val_t *a, const dd_val_t *b)
{
    return a->frac == b->frac && !strcmp(a->value, b->value) && !strcmp(a->said, b->said) && !strcmp(a->label, b->label);
}

/* to: -1 to the left end, +1 to the right one, each value kept on the way (n of them) */
static int dd_walk(int to, dd_val_t *keep)
{
    dd_val_t was, is;
    int n = 0, still = 0;
    dd_read(&was);
    if (keep)
        keep[n++] = was;
    for (int i = 0; i < DD_MOST - 1 && still < 3; i++) {
        dd_turn(to);
        dd_read(&is);
        still = dd_same(&was, &is) ? still + 1 : 0;
        if (keep && !still)
            keep[n++] = is;
        was = is;
    }
    return n;
}

/* an engine's own control, not a 6-op FM's: AUTO is under its lowest value, and a turn left from AUTO starts at the
 * middle again (sound_param_turn), so its left end is where it first says AUTO */
static int dd_walk_auto(dd_val_t *keep)
{
    static dd_val_t down[DD_MOST];
    int n = 0;
    dd_walk(1, 0);
    dd_read(&down[n++]);
    while (n < DD_MOST) {
        dd_turn(-1);
        dd_read(&down[n++]);
        if (!strcmp(down[n - 1].said, "AUTO"))
            break;
    }
    for (int i = 0; i < n; i++)
        keep[i] = down[n - 1 - i];
    return n;
}

/* the probe of one knob, in a child. ctx: the state it is probed in; track, engine, page as they are now */
static void dd_probe(const char *ctx, uint32_t enc, const char *how)
{
    if (!dd_child())
        return;
    static dd_snap_t a, b;
    dd_val_t def, first;
    uint32_t page = active_page, slot = 0, at = 0;
    dd_enc = enc;
    dd_index = enc >= EN_K1 && enc <= EN_K4 ? (int)(enc - EN_K1) : -1;
    if (dd_index >= 0)
        knob_address((uint32_t)dd_index, &page, &slot);
    const uint32_t tabs = tab_count(active_page, &at);
    dd_read(&def);
    dd_rec("knob");
    dd_ks("ctx", ctx);
    dd_ks("how", how);
    dd_ki("track", (long)track_sel);
    dd_ks("engine", ENGINE_ID[*track_engine(track_sel)]);
    dd_ks("page", PAGE_ID[active_page]);
    dd_ks("page_name", page_name(active_page));
    dd_ks("button", BTN_NAME[page_button(active_page)]);
    dd_ki("tab", (long)at);
    dd_ki("tabs", (long)tabs);
    dd_ki("knob", dd_index + 1);
    dd_ks("own_page", PAGE_ID[page % PAGE_N]);   /* (K4: the page whose knob it is) */
    dd_ki("own_slot", (long)slot);
    dd_ks("name", def.name);
    dd_ks("hint", def.hint);
    dd_ki("centred", def.centred);
    dd_ks("default", def.value[0] || dd_index < 0 ? def.value : dd_stands((uint32_t)dd_index));
    dd_ki("default_frac", def.frac);
    const int lock = dd_index >= 0 ? lock_param(page, slot) : -1;
    dd_ks("lock", lock >= 0 ? LOCK_ID[lock] : 0);
    int cc = -1;
    for (uint32_t i = 0; i < MIDI_CC_SLOTS && lock >= 0; i++)
        if (cc_param(i, track_sel) == lock)
            cc = MIDI_CC_NUM[i];
    dd_ki("cc", cc);
    int automatic = 0;
    if (active_page == PAGE_SOUND && dd_index >= 0) {
        grav_control_info_t info;
        if (knob_info(engine_shown(), sound_page_shown() - 1u, (uint32_t)dd_index, &info)) {
            dd_ks("control_kind", KIND_ID[info.kind]);
            dd_ki("control_offset", info.offset);
            dd_ki("control_max", info.max);
            automatic = info.kind < GC_FM;
        }
    }
    /* one detent each way: what it writes, and which LIVE targets read it */
    int base[PF_DJ];
    dd_snap(&a);
    for (uint32_t i = 0; i < PF_DJ; i++)
        base[i] = perf_base(i);
    dd_turn(-1);
    dd_read(&first);
    dd_snap(&b);
    const char *scope = dd_scope(&a, &b);
    int32_t live = -1;
    for (uint32_t i = 0; i < PF_DJ; i++)
        if (live < 0 && perf_base(i) != base[i])
            live = (int32_t)i;
    if (!strcmp(scope, "none")) {
        dd_turn(1);
        dd_turn(1);
        dd_snap(&b);
        scope = dd_scope(&a, &b);
        for (uint32_t i = 0; i < PF_DJ; i++)
            if (live < 0 && perf_base(i) != base[i])
                live = (int32_t)i;
    }
    dd_ks("scope", scope);
    if (live >= 0) {
        char t[24];
        perf_label((unsigned)live, t);
        dd_ks("live_target", t);
    }
    if (!automatic)
        dd_walk(-1, 0);
    const int n = automatic ? dd_walk_auto(dd_up) : dd_walk(1, dd_up);
    dd_ks("label", dd_up[n - 1].label);
    dd_ki("steps", n);
    fputs(",\"values\":[", dd);
    for (int i = 0; i < n; i++) {
        fputs(i ? "," : "", dd);
        dd_s(dd_up[i].value);
    }
    fputs("],\"said\":[", dd);
    for (int i = 0; i < n; i++) {
        fputs(i ? "," : "", dd);
        dd_s(dd_up[i].said);
    }
    fputs("],\"fracs\":[", dd);
    for (int i = 0; i < n; i++)
        fprintf(dd, "%s%d", i ? "," : "", (int)dd_up[i].frac);
    fputc(']', dd);
    dd_end();
    dd_done();
}

static void dd_knobs(const char *ctx, const char *how)   /* the page's K1..K3, and K4 if it has one */
{
    for (uint32_t i = 0; i < 4u; i++) {
        knob_t k = {.name = ""};
        if (i == 3u && !IS_PERF(active_page) && dial_count() < 4u &&
            active_page != PAGE_HOME)            /* (HOME's K4, SPEED, turns without a dial) */
            continue;
        if (!IS_PERF(active_page) && active_page != PAGE_DEBUG)
            knob_get(i, &k);
        if (active_page == PAGE_USB || (active_page == PAGE_DEBUG && i > 2u))
            continue;
        if ((active_page == PAGE_DEMOS || active_page == PAGE_BLE) && i)
            continue;                        /* (K1 alone) */
        if (active_page == PAGE_LINK && i > 1u)
            continue;
        if (k.name && !strcmp(k.name, "--"))
            continue;
        if (k.name && k.frac == KNOB_NONE && !k.name[0] && !IS_PERF(active_page) && active_page != PAGE_DEBUG)
            continue;
        dd_probe(ctx, EN_K1 + i, how);
    }
}

/* ---- a page reached as a hand does: its button tapped until it shows */
static int dd_go(uint32_t page)
{
    const uint32_t b = page_button(page);
    for (int n = 1; n <= 24; n++) {
        dd_tap(b);
        if (active_page == page)
            return n;
    }
    return 0;
}

static void dd_track(uint32_t t) { track_select(t); run_ms(40); }

static void dd_engine_set(uint32_t t, uint32_t e)   /* ALGO turned until it is there */
{
    dd_track(t);
    for (uint32_t i = 0; i < 64u && *track_engine(t) != e; i++)
        algo_turn(1);
    if (*track_engine(t) != e) {
        fprintf(stderr, "dump_data: ALGO does not reach %s\n", ENGINE_ID[e]);
        exit(2);
    }
    ui.splash_until = 0;
}

static void dd_page_rec(uint32_t page, uint32_t t, int presses)
{
    uint32_t at;
    const uint32_t n = tab_count(page, &at);
    dd_rec("page");
    dd_ks("page", PAGE_ID[page]);
    dd_ks("name", page_name(page));
    dd_ks("button", BTN_NAME[page_button(page)]);
    dd_ki("track", (long)t);
    dd_ki("presses", presses);
    dd_ki("tab", (long)at);
    dd_ki("tabs", (long)n);
    dd_end();
}

/* every page that is not a sound's, from power-on, for a synth and a drum track */
static void dd_pages(void)
{
    static const uint8_t PAGES[] = {PAGE_HOME, PAGE_TEMPO, PAGE_PATTERN, PAGE_SONG, PAGE_MOD, PAGE_ENV, PAGE_ENV_2, PAGE_ARP,
                                    PAGE_ARP_2, PAGE_RANDOM, PAGE_EUCLID, PAGE_KEYS, PAGE_FX_HALL, PAGE_FX_TAPE, PAGE_FX_ECHO, PAGE_MASTER,
                                    PAGE_GLUE, PAGE_EQ, PAGE_MIXER, PAGE_PAN, PAGE_MIX_FLT, PAGE_SC, PAGE_SC_TIME, PAGE_GLO, PAGE_MIDI,
                                    PAGE_USB, PAGE_BLE, PAGE_LINK, PAGE_SCREEN, PAGE_DEMOS, PAGE_DEBUG};
    for (uint32_t d = 0; d < 2u; d++)
        for (uint32_t i = 0; i < sizeof PAGES; i++) {
            const uint32_t page = PAGES[i];
            if (d && (page == PAGE_MOD || IS_ENV_PAGE(page) || page == PAGE_ARP || page == PAGE_ARP_2 || page == PAGE_KEYS))
                continue;                    /* (a drum track has none: they say S1-S4 ONLY) */
            if (!dd_child())
                continue;
            dd_track(d ? SYNTH_S_TRACKS : 0u);
            const int n = page == PAGE_HOME ? 0 : dd_go(page);
            if (page != PAGE_HOME && !n) {
                fprintf(stderr, "dump_data: %s not reached\n", PAGE_ID[page]);
                _exit(1);
            }
            dd_page_rec(page, track_sel, n);
            if (page == PAGE_RANDOM) {       /* (it varies steps: some there) */
                step_put_on(0);
                step_put_on(4);
            }
            if (page == PAGE_EUCLID)         /* (STEPS goes to the track's LENGTH, HITS to STEPS) */
                TRK.length = SEQ_STEPS;
            if (page == PAGE_SONG)           /* (its knobs are a row's: three there, the cursor on the second) */
                for (uint32_t r = 0; r < 3u; r++)
                    song_put(r, (song_row_t){0, 1, 0});
            if (page == PAGE_SONG)
                song.at = 1;
            if (page == PAGE_GLO)            /* (VOICES takes them from the other tracks: all four free) */
                for (uint32_t t = 1; t < SYNTH_S_TRACKS; t++)
                    set.trk_voices[t] = 0;
            dd_knobs(d ? "drum" : "synth", "page");
            dd_done();
        }
    for (uint32_t m = 0; m < 2u; m++) {      /* LIVE: HOME held, SEL; on it white key 4 its MAP */
        if (!dd_child())
            continue;
        dd_press(B_HOME);
        dd_tap(B_SEL);
        dd_release(B_HOME);
        ui.edit_down = 1;                    /* (scenes A and B caught, or MORPH has nothing to go between) */
        perf_key(0);
        perf_key(1);
        ui.edit_down = 0;
        if (m)
            perf_key(3);
        if (active_page != (m ? PAGE_MAP : PAGE_LIVE))
            _exit(1);
        dd_page_rec(active_page, 0, 1);
        dd_knobs("synth", m ? "HOME + SEL, white key 4" : "HOME + SEL");
        dd_done();
    }
}

/* a track's sound pages with one engine: every page, its place, its knobs */
static void dd_sound(uint32_t t, uint32_t e, int deep)
{
    if (!dd_child())
        return;
    dd_engine_set(t, e);
    ui.fm_deep[t] = (uint8_t)deep;
    ui.fm_op[t] = 0;
    const char *const ctx = SYNTH_IS_DRUM(t) ? "drum" : deep ? "synth, DEEP" : "synth";
    uint32_t n = 0;
    for (uint32_t i = 0; i < 40u; i++) {
        dd_tap(B_EDIT);
        if (i && !ui.sound_page[t])
            break;                           /* (round) */
        n++;
        dd_rec("sound_page");
        dd_ks("engine", ENGINE_ID[e]);
        dd_ks("ctx", ctx);
        dd_ki("track", (long)t);
        dd_ki("place", (long)ui.sound_page[t] + 1);
        dd_ki("presses", (long)i + 1);
        dd_ks("page", PAGE_ID[active_page]);
        dd_ks("name", page_name(active_page));
        fputs(",\"knobs\":[", dd);
        for (uint32_t k = 0; k < dial_count(); k++) {
            knob_t kn = {.name = ""};
            knob_get(k, &kn);
            fputs(k ? "," : "", dd);
            dd_s(kn.name);
        }
        fputs("]", dd);
        dd_end();
        /* FILTER .. OUTPUT are the same on every engine: once, on the first; an engine's own pages each time */
        const int tail = active_page != PAGE_OSC && active_page != PAGE_SOUND && active_page != PAGE_SHAPE &&
                         active_page != PAGE_CLICK;
        if (!tail || e == GRAV_ENGINE_VIRTUAL_ANALOG || (SYNTH_IS_DRUM(t) && e == GRAV_ENGINE_BASS_DRUM))
            dd_knobs(ctx, "page");
    }
    dd_rec("sound_pages");
    dd_ks("engine", ENGINE_ID[e]);
    dd_ks("ctx", ctx);
    dd_ki("count", (long)n);
    dd_ki("says", (long)sound_pages());
    dd_end();
    dd_done();
}

/* ---- held: a step on the grid, a step and EDIT, SEQ */
static void dd_held(void)
{
    for (uint32_t d = 0; d < 2u; d++)
        for (uint32_t m = 0; m < 2u; m++) {
            if (!dd_child())
                continue;
            dd_track(d ? SYNTH_S_TRACKS : 0u);
            dd_tap(B_SEQ);
            app_host_key(WHITE_KEYS[0], 100u, 0u);
            held_keys |= 1u << WHITE_KEYS[0];
            run_ms(60);
            if (ui.step_held != 0)
                _exit(1);
            if (m)
                dd_press(B_EDIT);
            for (uint32_t i = 0; i < (m ? 4u : 3u); i++)
                dd_probe(d ? "drum" : "synth", EN_K1 + i, m ? "step + EDIT" : "step");
            if (!m)
                dd_probe(d ? "drum" : "synth", EN_ALGO, "step");
            dd_done();
        }
    if (dd_child()) {                        /* SEQ held on HOME: every track's swing; the track doubled or halved */
        dd_press(B_SEQ);
        dd_probe("synth", EN_K2, "SEQ");
        dd_probe("synth", EN_K3, "SEQ");
        dd_done();
    }
    if (dd_child()) {                        /* HOME held, K4: the pattern */
        dd_press(B_HOME);
        dd_rec("held");
        dd_ks("how", "HOME + K4");
        const uint32_t was = seq.pattern;
        dd_enc = EN_K4;
        dd_index = 3;
        dd_turn(1);
        run_ms(60);
        dd_ks("label", ui.msg[0]);
        dd_ks("said", ui.msg[1]);
        dd_ki("from", (long)was);
        dd_ki("to", (long)seq.pattern);
        dd_end();
        dd_done();
    }
    if (dd_child()) {                        /* EDIT held, K4 on a 6-op FM: its QUICK and DEEP pages */
        dd_engine_set(0, GRAV_ENGINE_SIX_OP_1);
        dd_press(B_EDIT);
        for (int e = 1; e >= -1; e -= 2) {
            dd_enc = EN_K4;
            dd_index = 3;
            dd_turn(e);
            dd_rec("held");
            dd_ks("how", e > 0 ? "EDIT + K4 right" : "EDIT + K4 left");
            dd_ks("label", ui.msg[0]);
            dd_ks("said", ui.msg[1]);
            dd_ki("pages", (long)sound_pages());
            dd_end();
        }
        dd_done();
    }
}

/* ---- the engines */
static void dd_engines(void)
{
    for (uint32_t e = 0; e < GRAV_ENGINE_ALL; e++) {
        int synth = 0, drum = 0;
        for (uint32_t i = 0; i < GRAV_ENGINE_COUNT; i++)
            if (grav_engine_at(0, i) == e) synth = (int)i + 1;
        for (uint32_t i = 0; i < 6u; i++)
            if (grav_engine_at(1, i) == e) drum = (int)i + 1;
        dd_rec("engine");
        dd_ki("id", (long)e);
        dd_ks("enum", ENGINE_ID[e]);
        dd_ks("name", grav_engine_name(e));
        fputs(",\"osc\":[", dd);
        for (uint32_t k = 0; k < 3u; k++) {
            fputs(k ? "," : "", dd);
            dd_s(grav_engine_knob(e, k));
        }
        fputs("]", dd);
        dd_ki("algo_place_synth", synth);
        dd_ki("algo_place_drum", drum);
        dd_ki("cost", (long)grav_engine_cost(e));
        dd_ki("drum_kind", grav_drum_kind(e));
        dd_ki("fm", grav_controls_fm(e));
        if (synth) {                         /* (its share of a voice's RAM, built anew) */
            grav_plaits_voice_engine(0, e);
            dd_ki("ram", (long)grav_plaits_ram_used(0));
        }
        if (!grav_controls_fm(e) && synth) {
            fputs(",\"controls\":[", dd);
            for (uint32_t p = 0, k = 0, n = 0; p < grav_control_pages(e); k = k == 3u ? p++, 0u : k + 1u) {
                grav_control_info_t i;
                if (!grav_control_info(e, p, k, &i))
                    continue;
                fprintf(dd, "%s{\"page\":", n++ ? "," : "");
                dd_s(grav_control_page(e, p));
                fprintf(dd, ",\"knob\":%u,\"name\":", k + 1u);
                dd_s(i.name);
                fprintf(dd, ",\"kind\":\"%s\",\"offset\":%u,\"max\":%u}", KIND_ID[i.kind], i.offset, i.max);
            }
            fputs("]", dd);
        }
        dd_end();
    }
    for (uint32_t e = GRAV_ENGINE_SIX_OP_1; e <= GRAV_ENGINE_SIX_OP_3; e++) {
        uint32_t same = grav_control_pages(e) == grav_control_pages(GRAV_ENGINE_SIX_OP_1);
        for (uint32_t p = 0; p < grav_control_pages(e); p++)
            for (uint32_t k = 0; k < 4u; k++) {
                grav_control_info_t a = {0}, b = {0};
                const int x = grav_control_info(e, p, k, &a), y = grav_control_info(GRAV_ENGINE_SIX_OP_1, p, k, &b);
                same &= x == y && (!x || (!strcmp(a.name, b.name) && a.offset == b.offset && a.max == b.max &&
                                          a.kind == b.kind && a.bit == b.bit));
            }
        dd_rec("fm_controls_same");
        dd_ks("engine", ENGINE_ID[e]);
        dd_ki("same", (long)same);
        dd_ki("pages", (long)grav_control_pages(e));
        dd_end();
        int last = -1;
        for (uint32_t h = 0; h <= 100u; h++) {   /* K3 PATCH, a detent at a time: the patches it reaches */
            uint8_t raw[GRAV_CONTROL_BYTES] = {0};
            char n[11];
            const int at = h * 3264u / 10000u > 31u ? 31 : (int)(h * 3264u / 10000u);
            if (at == last)
                continue;
            last = at;
            grav_fm_patch(e, h, raw);
            grav_fm_patch_name(e, h, n);
            dd_rec("fm_patch");
            dd_ks("engine", ENGINE_ID[e]);
            dd_ki("index", at);
            dd_ki("k3", (long)h);
            dd_ks("name", n);
            dd_ki("algorithm", raw[134] + 1);
            dd_ki("feedback", raw[135]);
            dd_kb("raw", raw, GRAV_CONTROL_BYTES);
            dd_end();
        }
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {   /* a new FM-1's tracks */
        own_snd_t k;
        pown_snd_get(t, &k);
        dd_rec("track");
        dd_ki("track", (long)t);
        dd_ks("name", TRACK_NAME[t]);
        dd_ks("engine", ENGINE_ID[k.engine]);
        dd_kb("osc", k.osc, 3);
        if (SYNTH_IS_DRUM(t)) {
            dd_ki("tune", k.lfo[0]);
            dd_kb("shape", k.env, 3);
            dd_ki("note", DRUM_NOTE[t - SYNTH_S_TRACKS]);
        } else {
            dd_ki("voices", set.trk_voices[t]);
            dd_kb("lfo", k.lfo, 3);
            dd_kb("env", k.env, PRESET_ENV_N);
            dd_kb("flt", k.flt, PRESET_FLT_N);
        }
        dd_ki("midi_channel", set.midi_ch[t]);
        dd_ki("vol", set.vol[t]);
        dd_ki("send", set.send[t]);
        dd_ki("pan", set.pan[t]);
        dd_end();
    }
}

/* SPEECH's names: HARMONICS' banks from its left end, then each WORD BANK, and the words MORPH picks in each */
static void dd_speech(void)
{
    char bank[24], was[24] = "", w[24], last[24];
    track_select(0);
    set.trk_engine[0] = GRAV_ENGINE_SPEECH;
    for (int i = 0; i <= 100 + 7; i++) {
        const int own = i > 100 ? i - 101 : -1;
        const int32_t h = own < 0 ? i : 100;
        set.controls[0].value[3] = own < 0 ? GRAV_AUTO : (uint8_t)own;
        osc_params[0][2] = h;
        param_text(PAGE_OSC, 2, h, bank);
        if (own < 0 && !strcmp(bank, was))
            continue;
        snprintf(was, sizeof was, "%s", bank);
        dd_rec("speech");
        dd_ks("bank", bank);
        dd_ki("k3", h);
        dd_ki("word_bank", own);
        fputs(",\"words\":[", dd);
        last[0] = 0;
        for (int32_t m = 0, n = 0; m <= 100; m++) {
            if (!osc_name(1u, m, w) || !strcmp(w, last))
                continue;
            snprintf(last, sizeof last, "%s", w);
            fputs(n++ ? "," : "", dd);
            dd_s(w);
        }
        fputs("]", dd);
        dd_end();
    }
}

/* ---- the factory sounds: every id asked of preset_get, and the browser's own list */
static void dd_presets(void)
{
    static uint8_t listed[2][GRAV_ENGINE_ALL][256];
    memset(listed, 0, sizeof listed);
    for (uint32_t d = 0; d < 2u; d++) {
        track_select(d ? SYNTH_S_TRACKS : 0u);
        pb_open();
        dd_rec("browser");
        dd_ks("tracks", d ? "drum" : "synth");
        dd_ki("count", pb.n);
        dd_end();
        for (int i = 0; i < pb.n; i++)
            listed[d][pb_engine(i)][pb_id(i)] = 1;
        pb.open = 0;
    }
    track_select(0);
    for (uint32_t d = 0; d < 2u; d++)
        for (uint32_t i = 0; i < (d ? 6u : (uint32_t)GRAV_ENGINE_COUNT); i++) {
            const uint32_t e = grav_engine_at((int)d, i);
            for (int id = 0; id < 256; id++) {
                preset_t p;
                if (!preset_get(&user_presets, e, (int)d, id, &p))
                    continue;
                uint8_t env[PRESET_ENV_N];
                preset_env(&p, env);
                dd_rec("preset");
                dd_ki("id", id);
                dd_ks("name", preset_title(&user_presets, e, (int)d, id));
                dd_ks("engine", ENGINE_ID[e]);
                dd_ks("tracks", d ? "drum" : "synth");
                dd_ks("category", PRESET_CATEGORY[preset_category(e, id)]);
                dd_ki("browser", listed[d][e][id]);
                dd_kb("osc", p.osc, 3);
                if (d) {
                    dd_ki("tune", p.tune);
                    dd_kb("shape", p.shape, 3);
                } else {
                    dd_kb("lfo", p.lfo, 3);
                    dd_kb("env", env, PRESET_ENV_N);
                    dd_kb("flt", preset_filter(&p), PRESET_FLT_N);
                    dd_ki("vel", (long)preset_vel(&p));
                    dd_kb("chr", preset_chr(&p), PRESET_CHR_USED);
                }
                dd_kb("controls", (const uint8_t *)&p.controls, 8);   /* tune, level, aux, flags, accent, arp[3] */
                dd_ki("custom_fm", !!(p.controls.flags & GRAV_CUSTOM_FM));
                if (p.controls.flags & GRAV_CUSTOM_FM)
                    dd_ki("algorithm", p.controls.value[134] + 1);
                else if (!grav_controls_fm(e))
                    dd_kb("extra", p.controls.value, 8);
                dd_end();
            }
        }
}

/* ---- MIDI: the CC map as the firmware resolves it on each group of tracks, tried through its own MIDI in */
static void dd_midi(void)
{
    for (uint32_t d = 0; d < 2u; d++)
        for (uint32_t cc = 0; cc < 128u; cc++) {
            uint32_t i = 0;
            while (i < MIDI_CC_SLOTS && MIDI_CC_NUM[i] != cc)
                i++;
            if (i == MIDI_CC_SLOTS)
                continue;
            const uint32_t t = d ? SYNTH_S_TRACKS : 0u;
            const int p = cc_param(i, t);
            if (!dd_child())
                continue;
            dd_track(t);
            int32_t at[3] = {-1, -1, -1};
            static const uint8_t V[3] = {0, 64, 127};
            for (uint32_t k = 0; k < 3u && p >= 0; k++) {   /* (the value it sets, from 0, 64 and 127) */
                min_q[mi_w % MQ] = 0x0Bu | 0xB0u << 8 | cc << 16 | (uint32_t)V[k] << 24;
                min_port[mi_w++ % MQ] = PORT_USB;
                run_ms(60);
                at[k] = own_of(t, (uint32_t)p, 0);
            }
            dd_rec("cc");
            dd_ki("cc", (long)cc);
            dd_ks("tracks", d ? "drum" : "synth");
            dd_ks("lock", p >= 0 ? LOCK_ID[p] : 0);
            fprintf(dd, ",\"set\":[%d,%d,%d]", (int)at[0], (int)at[1], (int)at[2]);
            dd_end();
            dd_done();
        }
}

static void dd_meta(void)
{
    char t[24];
    dd_rec("meta");
    dd_ks("version", APP_VERSION);
    dd_ki("synth_tracks", SYNTH_S_TRACKS);
    dd_ki("drum_tracks", SYNTH_D_TRACKS);
    dd_ki("synth_voices", SYNTH_POLY_VOICES);
    dd_ki("steps", SEQ_STEPS);
    dd_ki("patterns", BANK_PATTERNS);
    dd_ki("locks", SEQ_LOCKS);
    dd_ki("lock_params", SEQ_LK_PARAMS);
    dd_ki("step_sounds", STEP_SOUNDS);
    dd_ki("step_notes", SEQ_NOTES);
    dd_ki("song_rows", SONG_ROWS);
    dd_ki("song_repeats", SONG_REPS);
    dd_ki("user_slots", PRESET_USERS);
    dd_ki("factory_a_engine", PRESET_FACTORY);
    dd_ki("engines_all", GRAV_ENGINE_ALL);
    dd_ki("engines_synth", GRAV_ENGINE_COUNT);
    dd_ki("voice_ram", 16 * 1024);
    dd_ki("sample_rate", 44100);
    dd_ki("block", APP_BLOCK);
    fputs(",\"live_targets\":[", dd);
    for (unsigned i = 0; i < PERF_N; i++) {
        perf_label(i, t);
        fputs(i ? "," : "", dd);
        dd_s(t);
    }
    fputs("],\"live_routes\":[", dd);
    for (unsigned k = 0, n = 0; k < 4; k++)
        for (unsigned j = 0; j < 4; j++) {
            const perf_route_t r = set.performance.route[k][j];
            if (!r.depth)
                continue;
            perf_label(r.dest, t);
            fprintf(dd, "%s{\"macro\":", n++ ? "," : "");
            dd_s(perf_names[k]);
            fprintf(dd, ",\"slot\":%u,\"target\":", j + 1);
            dd_s(t);
            fprintf(dd, ",\"depth\":%d}", r.depth);
        }
    fputs("],\"lfo_dest\":[", dd);
    for (unsigned i = 0; i < 4; i++) {
        fputs(i ? "," : "", dd);
        dd_s(LFO_DEST_NAME[i]);
    }
    fputs("],\"categories\":[", dd);
    for (unsigned i = 0; i < PRESET_CATEGORIES; i++) {
        fputs(i ? "," : "", dd);
        dd_s(PRESET_CATEGORY[i]);
    }
    fputs("]", dd);
    dd_end();
}

int main(int argc, char **argv)
{
    if (argc < 2 || !(dd = fopen(argv[1], "w"))) {
        fprintf(stderr, "usage: %s OUT.jsonl\n", argv[0]);
        return 2;
    }
    plat_host_dir = ".";
    midi_log = fopen("/dev/null", "w");
    boot();
    run_ms(4000);                            /* (past the logo) */
    dd_meta();
    if (dd_child()) { dd_engines(); dd_done(); }
    if (dd_child()) { dd_presets(); dd_done(); }
    if (dd_child()) { dd_speech(); dd_done(); }
    dd_midi();
    dd_pages();
    dd_held();
    for (uint32_t i = 0; i < GRAV_ENGINE_COUNT; i++) {
        dd_sound(0, grav_engine_at(0, i), 0);
        if (grav_engine_at(0, i) == GRAV_ENGINE_SIX_OP_1)
            dd_sound(0, GRAV_ENGINE_SIX_OP_1, 1);
    }
    for (uint32_t i = 0; i < 6u; i++)
        dd_sound(SYNTH_S_TRACKS, grav_engine_at(1, i), 0);
    fclose(dd);
    return 0;
}
