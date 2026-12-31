/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The sound's pages: which a track has, their tabs and names, each knob's value, name and text, a knob turned
 * (a lock while a step is held), ARP's and TAPE's QUALITY, whether the effect is wanted.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* the selected track's sound pages: OSC (a drum's DRUM), the engine's own (a drum's SHAPE and, 0.60, CLICK), a
 * synth's FILTER and FLT MOD, (0.71) CHARACTER and SUB (FLT_PAGES), OUTPUT */
#define DRUM_PAGES 4u                        /* a drum's: DRUM, SHAPE, CLICK, OUTPUT */
/* The storage validator visits all six operators. The UI visits just the selected one. */
static uint32_t extra_pages(uint32_t t, uint32_t e)
{
    if (!grav_controls_fm(e)) return grav_control_pages(e);
    return ui.fm_deep[t] ? FM_GLOBALS + FM_OP_PAGES : 2u;
}

/* EDIT order starts with routing and operator OSC in both modes. */
static uint32_t control_page(uint32_t e, uint32_t p)
{
    if (!grav_controls_fm(e) || !p) return p;
    if (p >= extra_pages(track_sel, e)) return grav_control_pages(e);
    if (p > 1u && p <= FM_GLOBALS) return p - 1u;
    return FM_GLOBALS + ui.fm_op[track_sel] * FM_OP_PAGES + (p == 1u ? 0u : p - FM_GLOBALS);
}

static int knob_info(uint32_t e, uint32_t p, uint32_t k, grav_control_info_t *info)
{
    return grav_control_info(e, control_page(e, p), k, info);
}

static uint32_t sound_pages(void)
{
    return SYNTH_IS_DRUM(track_sel) ? DRUM_PAGES : 2u + FLT_PAGES + extra_pages(track_sel, *track_engine(track_sel));
}

static uint32_t pages_shown(void)            /* the sound shown's pages, its tabs (a step's held: its) */
{
    return SYNTH_IS_DRUM(track_sel) ? DRUM_PAGES : 2u + FLT_PAGES + extra_pages(track_sel, engine_shown());
}

static uint32_t sound_page_kind(uint32_t p, uint32_t n)   /* sound page p of n: its PAGE_* */
{
    return p == 0 ? PAGE_OSC : p + 1u >= n ? PAGE_OUTPUT :
           SYNTH_IS_DRUM(track_sel) ? (p == 1u ? PAGE_SHAPE : PAGE_CLICK) :
           p + 6u == n ? PAGE_FILTER : p + 5u == n ? PAGE_FLT_MOD : p + 4u == n ? PAGE_CHARACTER :
           p + 3u == n ? PAGE_SUB : p + 2u == n ? PAGE_UNISON : PAGE_SOUND;
}

static void sound_activate(uint32_t page)
{
    ui.sound_page[track_sel] = (uint8_t)(page % sound_pages());
    active_page = home_page = (uint8_t)sound_page_kind(ui.sound_page[track_sel], sound_pages());
    ui.redraw = 1;
}

/* the track's sound page again where it was (its kind) once its engine changed: OSC, FILTER, FLT MOD, CHARACTER,
 * SUB and OUTPUT by their places, an engine's own page by its number if the engine has it (else OSC) */
static void sound_page_fit(uint32_t t)
{
    if (t != track_sel || !IS_SOUND_PAGE(active_page)) {
        if (ui.sound_page[t] >= (SYNTH_IS_DRUM(t) ? DRUM_PAGES : 2u + FLT_PAGES + extra_pages(t, *track_engine(t))))
            ui.sound_page[t] = 0;
        return;
    }
    const uint32_t n = sound_pages(), p = ui.sound_page[t];
    const uint32_t q = active_page == PAGE_OSC ? 0u : TAIL_BACK(active_page) ? n - TAIL_BACK(active_page) :
                       sound_page_kind(p, n) == active_page ? p : 0u;
    sound_activate(q);
}

/* (0.71) a synth track's CHARACTER, SUB, (0.72) UNISON page: its K1's place in chr[] (PRESET_CHR_*) */
static uint32_t chr_base(uint32_t page)
{
    return page == PAGE_CHARACTER ? PRESET_CHR_DRIVE : page == PAGE_SUB ? PRESET_CHR_SUB : PRESET_CHR_UNISON;
}

/* (1.4) the master bus's knob (BUS_*) under K1..K4 on GLUE and EQ */
static uint32_t bus_index(uint32_t page, uint32_t i)
{
    return page == PAGE_MASTER ? (uint32_t)BUS_GAIN : (page == PAGE_EQ ? (uint32_t)BUS_LOW : 0u) + i % 4u;
}

static int bus_eq_on(void)                   /* a band up or down */
{
    return bus_knob[BUS_LOW] != BUS_FLAT || bus_knob[BUS_MID] != BUS_FLAT || bus_knob[BUS_HIGH] != BUS_FLAT;
}

/* a page's knob: K1..K3 (index 0..2) on OSC, MOD, ENV, the FX pages and a drum's SHAPE (not GLO's, nor MIX's
 * QUALITY). A drum track's OSC is its DRUM page: TUNE, DECAY (MORPH), TONE (TIMBRE) */
static kval_t *param_of(uint32_t page, uint32_t index)
{
    const uint32_t d = (track_sel - SYNTH_S_TRACKS) % SYNTH_D_TRACKS;
    if (page == PAGE_OSC && SYNTH_IS_DRUM(track_sel))
        return index == 0u ? &drum_tune[d] : &osc_params[track_sel][2u - index];
    if (page == PAGE_OSC)
        return &osc_params[track_sel][index];
    if (page == PAGE_SHAPE)
        return &drum_shape[d][index % 3u];
    if (page == PAGE_MOD)                    /* the selected track's (a drum's: none) */
        return SYNTH_IS_DRUM(track_sel) ? &no_param : &trk_mod[track_sel][index % 3u];
    if (page == PAGE_ENV)
        return SYNTH_IS_DRUM(track_sel) ? &no_param : &trk_env[track_sel][index % 3u];
    if (page == PAGE_ENV_2)                  /* (0.58) SUSTAIN, CURVE; (0.59) RANGE */
        return SYNTH_IS_DRUM(track_sel) ? &no_param : &trk_env[track_sel][PRESET_ENV_SUSTAIN + index % 3u];
    if (page == PAGE_FLT_MOD && index == 2u)   /* (0.62) VEL */
        return SYNTH_IS_DRUM(track_sel) ? &no_param : &trk_vel[track_sel];
    if (page == PAGE_FILTER || page == PAGE_FLT_MOD)   /* a synth track's filter */
        return SYNTH_IS_DRUM(track_sel) ? &no_param :
               &trk_flt[track_sel][(page == PAGE_FILTER ? 0u : 3u) + index % 3u];
    if (page == PAGE_CHARACTER || page == PAGE_SUB || page == PAGE_UNISON)   /* (0.71) its CHARACTER, SUB; 0.72 UNISON */
        return SYNTH_IS_DRUM(track_sel) ? &no_param : &trk_chr[track_sel][chr_base(page) + index % 3u];
    if (page == PAGE_MASTER) return &master_color[index % 3u];
    static const uint8_t FX_SLOT[3][3] = {{FX_HALL, FX_HALL_TIME, FX_TONE}, {FX_N, FX_DIFFUSE, FX_MOD},
                                          {FX_ECHO, FX_ECHO_TIME, FX_FEEDBACK}};
    const uint32_t slot = FX_SLOT[(page - PAGE_FX_HALL) % 3u][index % 3u];
    return slot < FX_N ? &fx_params[slot] : &fx_quality;   /* (TAPE's K1: QUALITY) */
}

/* K4 shortcuts reuse the destination parameter, including formatting and save logic. */
static int fourth_target(uint32_t page, uint32_t *dest, uint32_t *slot)
{
    *slot = 0;
    switch (page) {
    case PAGE_OSC: case PAGE_SHAPE: case PAGE_CLICK:
        *dest = PAGE_OUTPUT; *slot = !SYNTH_IS_DRUM(track_sel); break;
    case PAGE_OUTPUT: *dest = SYNTH_IS_DRUM(track_sel) ? PAGE_CLICK : PAGE_FILTER; break;
    case PAGE_FILTER: *dest = PAGE_FLT_MOD; break;
    case PAGE_CHARACTER: case PAGE_SUB:      /* (0.71) the one's K4 the other's K1: SUB's LEVEL, DRIVE */
        if (SYNTH_IS_DRUM(track_sel)) return 0;
        *dest = page == PAGE_CHARACTER ? PAGE_SUB : PAGE_CHARACTER;
        break;
    case PAGE_UNISON: case PAGE_KEYS:        /* (0.72) the track's VOICES (GLO's), its stacks' voices; 1.12 its chords' */
        if (SYNTH_IS_DRUM(track_sel)) return 0;
        *dest = PAGE_GLO;
        break;
    case PAGE_FLT_MOD: case PAGE_MOD: case PAGE_ENV: case PAGE_ENV_2:
        if (SYNTH_IS_DRUM(track_sel)) return 0;
        *dest = page == PAGE_ENV ? PAGE_ENV_2 : page == PAGE_ENV_2 ? PAGE_ENV : PAGE_FILTER;
        *slot = page == PAGE_ENV_2 ? 2u : 0u;
        break;
    case PAGE_FX_HALL: *dest = PAGE_FX_TAPE; *slot = 1; break;
    case PAGE_FX_TAPE: case PAGE_FX_ECHO: *dest = PAGE_FX_HALL; break;
    case PAGE_ARP:
        if (SYNTH_IS_DRUM(track_sel)) return 0;
        *dest = PAGE_ARP_2; break;
    case PAGE_ARP_2:                         /* (0.70) its RATE */
        if (SYNTH_IS_DRUM(track_sel)) return 0;
        *dest = PAGE_ARP; *slot = 1; break;
    case PAGE_MIXER: *dest = PAGE_PAN; break;
    case PAGE_PAN: case PAGE_MIX_FLT: *dest = PAGE_MIXER; break;   /* (0.70) the track's VOL */
    default: return 0;
    }
    return 1;
}

static void knob_address(uint32_t index, uint32_t *page, uint32_t *slot)
{
    *page = active_page;
    *slot = index;
    if (index == 3u && !fourth_target(active_page, page, slot)) *slot = index;
}

static int op_selector(void)
{
    return active_page == PAGE_SOUND && grav_controls_fm(engine_shown()) && sound_page_shown() == 2u;
}

static int32_t param_value(uint32_t page, uint32_t index)
{
    uint32_t dest, slot;
    if (IS_BUS_KNOB(page, index)) return bus_knob[bus_index(page, index)];
    if (index == 3u && fourth_target(page, &dest, &slot)) { page = dest; index = slot; }
    if (index == 3u && op_selector()) return ui.fm_op[track_sel] + 1;
    if (index == 3u && page != PAGE_SOUND) return -1;
    if (page == PAGE_FX_TAPE && index == 0) return fx_quality;
    if (page == PAGE_SOUND) {
        grav_control_info_t info;
        if (!knob_info(engine_shown(), sound_page_shown() - 1u, index, &info)) return -1;
        if (grav_controls_fm(engine_shown()) && !(controls_shown()->flags & GRAV_CUSTOM_FM)) {
            grav_controls_t c = *controls_shown();
            grav_fm_patch(engine_shown(), osc_shown(2), c.value);
            return grav_control_read(&c, &info);
        }
        return grav_control_read(controls_shown(), &info);
    }
    if (page == PAGE_OUTPUT) {
        const grav_controls_t *c = controls_shown();
        if (SYNTH_IS_DRUM(track_sel)) return index == 0 ? c->level : index == 1 ? c->accent : !!(c->flags & GRAV_DRUM_HOLD);
        return index == 0 ? c->tune : index == 1 ? c->level : c->aux;
    }
    if (page == PAGE_CLICK) {                /* (0.60) a drum's CLICK, COLOR: its controls' AUX and TUNE, which a
                                              * drum had no use for (0 and 50: no click, its colour mid-way); (0.61) a
                                              * snare's BODY, HI HAT's CLEAN: its third OSC byte (0: none) */
        const grav_controls_t *c = controls_shown();
        if (!SYNTH_IS_DRUM(track_sel) || index > 2u || (index == 2u && !drum_k3(engine_shown())))
            return -1;
        if (index == 2u)
            return sound_shown() ? sound_shown()->osc[2] : osc_params[track_sel][2];
        return index ? c->tune : c->aux;
    }
    if (!IS_SOUND_PAGE(page) && page != PAGE_MOD && !IS_ENV_PAGE(page) && !IS_FX_PAGE(page)) return -1;
    const step_sound_t *o = sound_shown();   /* a step's held: its sound's */
    if (page == PAGE_FLT_MOD && index == 2u)   /* (0.62: its K3 VEL; 0.52..0.61 none) */
        return SYNTH_IS_DRUM(track_sel) ? -1 : o ? o->vel : trk_vel[track_sel];
    if (page == PAGE_FILTER && index == 2u)   /* (0.72) TYPE: with the models */
        return SYNTH_IS_DRUM(track_sel) ? -1 :
               o ? flt_knob(o->flt[PRESET_FLT_TYPE], o->chr[PRESET_CHR_MODEL]) :
                   flt_knob(trk_flt[track_sel][PRESET_FLT_TYPE], trk_chr[track_sel][PRESET_CHR_MODEL]);
    if (o && (page == PAGE_FILTER || page == PAGE_FLT_MOD))
        return o->flt[(page == PAGE_FILTER ? 0u : 3u) + index % 3u];
    if (o && (page == PAGE_CHARACTER || page == PAGE_SUB || page == PAGE_UNISON))   /* (0.71; 0.72 UNISON) */
        return SYNTH_IS_DRUM(track_sel) ? -1 : o->chr[chr_base(page) + index % 3u];
    if (o && page == PAGE_OSC)
        return SYNTH_IS_DRUM(track_sel) ? (index == 0u ? o->tune : o->osc[2u - index % 3u]) : o->osc[index % 3u];
    if (o && page == PAGE_SHAPE)
        return o->shape[index % 3u];
    if (o && o->mod_set == PRESET_MOD && !SYNTH_IS_DRUM(track_sel) && (page == PAGE_MOD || IS_ENV_PAGE(page)))
        return page == PAGE_MOD ? o->lfo[index % 3u] : o->env[(page == PAGE_ENV ? 0u : PRESET_ENV_SUSTAIN) + index % 3u];
    return *param_of(page, index);
}

/* drawn from the middle: a control that goes either way, a synth's and a drum's TUNE, the filter's ENV AMT (0 there) */
static int param_centred(uint32_t page, uint32_t index)
{
    if (page == PAGE_SOUND) {
        grav_control_info_t i;
        return knob_info(engine_shown(), sound_page_shown() - 1u, index, &i) &&
               (i.kind == GC_SIGNED || i.kind == GC_FM_SIGNED);
    }
    return (page == PAGE_OUTPUT && index == 0u && !SYNTH_IS_DRUM(track_sel)) ||
           (page == PAGE_OSC && index == 0u && SYNTH_IS_DRUM(track_sel)) ||
           (page == PAGE_FLT_MOD && index == 0u);   /* (0.52: ENV AMT, either way) */
}

/* a knob's name: a drum track's DRUM and SHAPE pages by its drum (dsp/grav_drums.h) */
static const char *param_name(uint32_t page, uint32_t index)
{
    if (page == PAGE_SOUND) {
        grav_control_info_t info;
        return knob_info(engine_shown(), sound_page_shown() - 1u, index, &info) ? info.name : "--";
    }
    if (page == PAGE_OUTPUT) {
        static const char *const out[2][3] = {{"TUNE","LEVEL","AUX MIX"},{"LEVEL","ACCENT","HOLD"}};
        return out[SYNTH_IS_DRUM(track_sel)][index];
    }
    static const char *const DRUM[3] = {"TUNE", "DECAY", "TONE"};
    static const char *const SHAPE[3][3] = {{"PUNCH", "SWEEP", "DRIVE"}, {"SNAPPY", "DRIVE", "DRIVE OUT"},
                                            {"NOISE", "DRIVE", "DRIVE OUT"}};   /* (1.7: LEVEL until then, as K4's own) */
    if (page == PAGE_OSC && SYNTH_IS_DRUM(track_sel))
        return DRUM[index % 3u];
    if (page == PAGE_CLICK && index == 2u && SYNTH_IS_DRUM(track_sel) && drum_k3(engine_shown()))
        return drum_k3(engine_shown());      /* (0.61) BODY, CLEAN */
    if (page == PAGE_SHAPE) {
        const int kind = grav_drum_kind(engine_shown());
        return SHAPE[kind > 0 ? kind : 0][index % 3u];
    }
    if (page == PAGE_OSC)                    /* by what each does on the engine: WAVESHAPE's FOLD, ASYMMETRY,
                                              * CURVE; FM 2-OP's INDEX, FEEDBACK, RATIO */
        return grav_engine_knob(engine_shown(), index);
    return PARAM_NAME[page][index % 3u];
}

/* the selected track's sound page i by its name, as its tab has it: OSC (a drum's DRUM), the engine's own pages
 * (a 6-op FM's operators' OP 1 ...; a drum's SHAPE), OUTPUT */
static void sound_tab_name(uint32_t i, char *title)
{
    const uint32_t n = pages_shown(), e = engine_shown();
    title[0] = 0;
    if (i >= n)                              /* (0.51: a step's sound without the page) */
        text_cat(title, "--");
    else if (i == 0u)
        text_cat(title, SYNTH_IS_DRUM(track_sel) ? "DRUM" : "OSC");
    else if (i + 1u >= n)
        text_cat(title, "OUTPUT");
    else if (SYNTH_IS_DRUM(track_sel))
        text_cat(title, i == 1u ? "SHAPE" : "CLICK");
    else if (i + 6u >= n)                    /* (0.71: CHARACTER, SUB too; 0.72 UNISON) */
        text_cat(title, PAGE_NAME[sound_page_kind(i, n)]);   /* (not page_name: it asks this for PAGE_SOUND) */
    else {
        const uint32_t cp = control_page(e, i - 1u);
        if (grav_controls_fm(e) && cp >= FM_GLOBALS) {
            text_cat(title, "OP "); text_num(title, "", ui.fm_op[track_sel] + 1u); text_cat(title, " ");
        }
        text_cat(title, grav_control_page(e, cp));
    }
}

/* the tabs: the pages of a page's button, in its order (EDIT's: sound_pages); *at the page's place there */
static const uint8_t TABS_GLO[] = {PAGE_GLO, PAGE_MIDI, PAGE_USB,
#if FM1B_BLE
                                   PAGE_BLE,     /* (0.63; a build without Bluetooth: no page) */
                                   PAGE_BT_AUDIO,   /* (1.10) */
#endif
                                   PAGE_LINK,    /* (1.6) */
                                   PAGE_SCREEN, PAGE_DEMOS, PAGE_DEBUG};
static const uint8_t TABS_FX[] = {PAGE_FX_HALL, PAGE_FX_TAPE, PAGE_FX_ECHO, PAGE_MASTER, PAGE_GLUE, PAGE_EQ};
static const uint8_t TABS_ARP[] = {PAGE_ARP, PAGE_ARP_2, PAGE_RANDOM, PAGE_EUCLID, PAGE_KEYS};
static const uint8_t TABS_SEL[] = {PAGE_MIXER, PAGE_PAN, PAGE_MIX_FLT, PAGE_SC, PAGE_SC_TIME};
static const uint8_t TABS_LIVE[] = {PAGE_LIVE};
static const uint8_t TABS_HOME[] = {PAGE_HOME, PAGE_TEMPO, PAGE_PATTERN, PAGE_SONG};
static const uint8_t TABS_MOD[] = {PAGE_MOD};
static const uint8_t TABS_ENV[] = {PAGE_ENV, PAGE_ENV_2};

static const uint8_t *tab_list(uint32_t page, uint32_t *n)   /* 0: EDIT's (sound_pages) */
{
#define TABS(a) (*n = sizeof a / sizeof a[0], a)
    for (uint32_t i = 0; i < sizeof TABS_GLO; i++)
        if (TABS_GLO[i] == page) return TABS(TABS_GLO);
    if (page == PAGE_LIVE) return TABS(TABS_LIVE);
    if (IS_FX_PAGE(page)) return TABS(TABS_FX);
    if (IS_VARY_PAGE(page) && SYNTH_IS_DRUM(track_sel)) return *n = 2u, TABS_ARP + 2;   /* (1.11) */
    if (IS_ARP_PAGE(page)) return TABS(TABS_ARP);
    if (IS_MIXER_PAGE(page)) return TABS(TABS_SEL);
    if (IS_HOME_PAGE(page)) return TABS(TABS_HOME);
    if (page == PAGE_MOD) return TABS(TABS_MOD);
    if (IS_ENV_PAGE(page)) return TABS(TABS_ENV);
#undef TABS
    *n = pages_shown();
    return 0;
}

static uint32_t tab_count(uint32_t page, uint32_t *at)   /* how many tabs; *at the page's */
{
    uint32_t n;
    const uint8_t *l = tab_list(page, &n);
    *at = 0;
    if (!l)
        *at = sound_page_shown();            /* (0.51: past the last, a step's sound without it: none lit) */
    else
        for (uint32_t i = 0; i < n; i++)
            if (l[i] == page) *at = i;
    return n;
}

static void tab_name(uint32_t page, uint32_t i, char *t)   /* the page's group's tab i, by its name */
{
    uint32_t n;
    const uint8_t *l = tab_list(page, &n);
    if (!l)
        sound_tab_name(i, t);
    else {
        t[0] = 0;
        text_cat(t, PAGE_NAME[l[i]]);
    }
}

static const char *page_name(uint32_t page)   /* a drum track's OSC: DRUM */
{
    if (page == PAGE_SOUND) {
        static char title[24];
        sound_tab_name(sound_page_shown(), title);
        return title;
    }
    if (page == PAGE_HOME && ui.step_mode)   /* HOME's page in step mode: SEQ */
        return "SEQ";
    return page == PAGE_OSC && SYNTH_IS_DRUM(track_sel) ? "DRUM" : PAGE_NAME[page];
}

/* another page: its tabs show it; a screen reader hears it and its place, "PAGE MIDI, 2 OF 7" (the bottom
 * band said PAGE MIDI until 0.49) */
static void page_said(void)
{
    char t[48];
    uint32_t at;
    const uint32_t c = tab_count(active_page, &at);
    ui.redraw = 1;
    if (!ann_on())
        return;
    t[0] = 0;
    text_cat(t, "PAGE ");
    text_cat(t, page_name(active_page));
    if (c > 1u) {
        text_num(t, ", ", at + 1u);
        text_num(t, " OF ", c);
    }
    ann_say(t, 0, ANN_NOW);
}

static void hz_text(float hz, char *t)       /* a frequency: 20 .. 990, then 1.0K .. 19.9K */
{
    t[0] = 0;
    if (hz < 995.0f) {
        int_text((int32_t)(hz + 0.5f), t);
        return;
    }
    const int32_t d = (int32_t)(hz * 0.01f + 0.5f);   /* (tenths of a kHz) */
    int_text(d / 10, t);
    text_num(t, ".", d % 10);
    text_cat(t, "K");
}

/* (0.59) the envelope's RANGE as the knobs show it: the step held's lock of it, its sound's, the track's */
static uint32_t env_range_shown(void)
{
    const step_sound_t *o = sound_shown();
    int32_t r = o && o->mod_set == PRESET_MOD ? o->env[PRESET_ENV_RANGE] : trk_env[track_sel][PRESET_ENV_RANGE];
    if (ui.step_mode && ui.lock_held) {
        const int v = seq_lock_get(&seq.pat, track_sel, lock_first(), SEQ_LK_RANGE);
        if (v >= 0)
            r = v;
    }
    return r != 0;
}

/* (0.62) SPEECH's model at HARMONICS (h 0..100; its WORD BANK over it, as Plaits has it): -3 its vowels, -2 SAM's,
 * -1 LPC's phonemes, 0.. a bank of words (SPEECH_BANK_NAME). (0.64) The sixth, Terykons' own words, by WORD BANK
 * alone: HARMONICS picks among the five as before */
static const char *const SPEECH_BANK_NAME[9] = {"VOWELS", "SAM", "LPC", "COLORS", "NUMBERS", "LETTERS", "NATO",
                                                "SYNTH", "TERYKONS"};
static const char *const SPEECH_WORDS[] = {
    "RED", "ORANGE", "YELLOW", "GREEN", "BLUE", "INDIGO", "VIOLET",
    "ZERO", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE", "TEN",
    "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V",
    "W", "X", "Y", "Z",
    "ALPHA", "BRAVO", "CHARLIE", "DELTA", "ECHO", "FOXTROT", "GOLF", "HOTEL", "INDIA", "JULIET", "KILO", "LIMA",
    "MIKE", "NOVEMBER", "OSCAR", "PAPA", "QUEBEC", "ROMEO", "SIERRA", "TANGO", "UNIFORM", "VICTOR", "WHISKEY",
    "XRAY", "YANKEE", "ZULU",
    "ANALOG", "CIRCUIT", "CLOCK", "CONTROL", "DIGITAL", "ELECTRONIC", "FILTER", "FREQUENCY", "GENERATOR",
    "INSTRUMENT", "KNOB", "MACHINE", "MODULAR", "MODULATOR", "OPERATOR", "OSCILLATOR", "PATCH", "SEQUENCER",
    "SYNTHESIZER", "VCA", "VOLTAGE", "WAVEFORM",
    "UKRAINE", "WIN", "GRAVCODE", "DEVELOPMENT"};
static const uint8_t SPEECH_BANK_WORDS[6] = {7, 11, 26, 26, 22, 4};
_Static_assert(sizeof SPEECH_WORDS / sizeof SPEECH_WORDS[0] == 96, "the six banks' words");

static int speech_bank(uint32_t h, const grav_controls_t *c)
{
    const float group = (float)h * 0.06f;
    if (group <= 0.5f) return -3;
    if (group <= 1.5f) return -2;
    if (group <= 2.0f) return -1;
    if (c->value[3] != GRAV_AUTO && c->value[3] <= 6u)   /* (its WORD BANK; 0.64: 6, Terykons' words) */
        return (int)c->value[3] - 1;
    return clamp((int32_t)((group - 2.0f) * 1.65f), 0, 5) - 1;
}

/* (0.62) OSC's knob as a name: a 6-OP engine's patch (HARMONICS; its own, edited, a number), SPEECH's model or bank
 * (HARMONICS) and, a bank of words, the word (MORPH). 0: a number */
static int osc_name(uint32_t index, int32_t value, char *t)
{
    const uint32_t e = engine_shown();
    t[0] = 0;
    if (SYNTH_IS_DRUM(track_sel) || value < 0 || value > 100)
        return 0;
    if (index == 2u && e >= GRAV_ENGINE_SIX_OP_1 && e <= GRAV_ENGINE_SIX_OP_3) {
        if (controls_shown()->flags & GRAV_CUSTOM_FM)
            return 0;
        char n[11];
        grav_fm_patch_name(e, (uint32_t)value, n);
        text_cat(t, n);
        return t[0] != 0;
    }
    if (e != GRAV_ENGINE_SPEECH || index == 0u)
        return 0;
    const int bank = speech_bank(index == 2u ? (uint32_t)value : osc_shown(2), controls_shown());
    if (index == 2u) {
        text_cat(t, SPEECH_BANK_NAME[bank + 3]);
        return 1;
    }
    if (bank < 0)
        return 0;
    uint32_t first = 0;
    for (int b = 0; b < bank; b++)
        first += SPEECH_BANK_WORDS[b];
    const uint32_t n = SPEECH_BANK_WORDS[bank];
    uint32_t w = (uint32_t)value * n / 100u;
    text_cat(t, SPEECH_WORDS[first + (w < n ? w : n - 1u)]);
    return 1;
}

static void param_text(uint32_t page, uint32_t index, int32_t value, char *t)
{
    if (page == PAGE_OSC && osc_name(index, value, t))   /* (0.62) */
        return;
    if (page == PAGE_ENV && !SYNTH_IS_DRUM(track_sel)) {   /* (0.59) ATTACK, DECAY, RELEASE in ms (env_ms) */
        t[0] = 0;
        int_text(env_ms(index, (uint32_t)value, env_range_shown()), t);
        return;
    }
    if (page == PAGE_ENV_2 && index == 2u) {   /* (0.59) RANGE */
        t[0] = 0;
        text_cat(t, RANGE_NAME[clamp(value, 0, (int32_t)PRESET_RANGES - 1)]);
        return;
    }
    if (page == PAGE_FILTER && index == 0u) {   /* CUTOFF in Hz (as it sounds at C4, no envelope, no LFO) */
        t[0] = 0;
        hz_text(8.1757989f * fm_exp2f((15.0f + (float)value * 1.2f) * (1.0f / 12.0f)), t);
        return;
    }
    if (page == PAGE_CLICK && index == 1u) {   /* (0.60) a drum's COLOR: its click's centre in Hz (400 .. 10 k,
                                                * dsp/grav_drums.h) */
        t[0] = 0;
        hz_text(400.0f * fm_exp2f((float)value * (55.7f / 1200.0f)), t);
        return;
    }
    if (page == PAGE_FILTER && index == 2u) {   /* TYPE */
        t[0] = 0;
        text_cat(t, FLT_TYPE_NAME[clamp(value, 0, (int32_t)FLT_KNOB_TYPES - 1)]);
        return;
    }
    if (page == PAGE_CHARACTER && index == 1u) {   /* (0.71) its TYPE */
        t[0] = 0;
        text_cat(t, CHR_TYPE_NAME[clamp(value, 0, (int32_t)PRESET_CHR_TYPES - 1)]);
        return;
    }
    if (page == PAGE_UNISON && index == 0u) {   /* (0.72) UNISON: OFF, or the voices a note takes */
        t[0] = 0;
        if (value <= 0) text_cat(t, "OFF");
        else int_text(clamp(value, 0, (int32_t)PRESET_UNISONS - 1) + 1, t);
        return;
    }
    if (page == PAGE_SUB && index) {         /* (0.71) its WAVE, OCTAVE */
        t[0] = 0;
        text_cat(t, index == 1u ? SUB_WAVE_NAME[clamp(value, 0, (int32_t)PRESET_SUB_WAVES - 1)]
                                : SUB_OCT_NAME[clamp(value, 0, (int32_t)PRESET_SUB_OCTS - 1)]);
        return;
    }
    if (page == PAGE_ENV_2 && index == 1u) {   /* (0.58) CURVE */
        t[0] = 0;
        text_cat(t, CURVE_NAME[clamp(value, 0, (int32_t)PRESET_CURVES - 1)]);
        return;
    }
    if (page == PAGE_FLT_MOD && index == 0u) {   /* ENV AMT: -50 .. +50 */
        t[0] = value < 50 ? '-' : '+';
        int_text(value < 50 ? 50 - value : value - 50, t + 1);
        if (value == 50)
            int_text(0, t);
        return;
    }
    if (page == PAGE_SOUND) {
        grav_control_info_t i;
        t[0] = 0;
        if (!knob_info(engine_shown(), sound_page_shown() - 1u, index, &i)) { text_cat(t,"--"); return; }
        if (value == GRAV_AUTO) { text_cat(t,"AUTO"); return; }
        if (i.kind == GC_STEP) {
            if (engine_shown() == GRAV_ENGINE_CHIPTUNE && i.offset == 3) {
                static const char *const mode[] = {"UP","DOWN","UP/DOWN","RANDOM"};
                text_cat(t, mode[value]);
            } else if (engine_shown() == GRAV_ENGINE_CHIPTUNE && i.offset == 4) int_text(1 << value, t);
            else if (!value) text_cat(t,"VOWEL");
            else int_text(value, t);
            return;
        }
        if (i.kind == GC_FM && i.offset == 142) {
            static const char *const wave[] = {"TRI","SAW DN","SAW UP","SQUARE","SINE","S&H"};
            text_cat(t, wave[value]); return;
        }
        if (i.kind == GC_FM && i.offset < 126 && (i.offset % 21 == 11 || i.offset % 21 == 12)) {
            static const char *const curve[] = {"-LIN","-EXP","+EXP","+LIN"};
            text_cat(t, curve[value]); return;
        }
        if (i.kind == GC_FM && i.offset < 126 && i.offset % 21 == 18 && value == 0) {
            uint8_t raw[GRAV_CONTROL_BYTES];
            const uint8_t *patch = controls_shown()->value;   /* (0.63: a step's sound shown: its own, not the track's) */
            if (!(controls_shown()->flags & GRAV_CUSTOM_FM)) {
                grav_fm_patch(engine_shown(), osc_shown(2), raw);
                patch = raw;
            }
            text_cat(t, patch[i.offset - 1] ? "0" : "0.5");
            return;
        }
        if (i.kind == GC_BOOL || i.kind == GC_FM_BOOL || i.kind == GC_FM_BIT) {
            if (i.kind == GC_FM_BOOL && i.offset < 126 && i.offset % 21 == 17) text_cat(t, value ? "FIXED" : "RATIO");
            else text_cat(t, value ? "ON" : "OFF");
        } else {
            if (i.kind == GC_SIGNED) value -= 50;
            else if (i.kind == GC_FM_SIGNED) value -= i.offset == 144 ? 24 : 7;
            else if (i.kind == GC_FM && i.offset == 134) value++;
            int_text(value, t);
        }
    } else if (page == PAGE_FX_TAPE && index == 0) {
        static const char *const quality[] = {"DIGITAL","VINTAGE","CLEAN","DIRTY"};
        t[0] = 0; text_cat(t, quality[value % GRAV_FX_QUALITIES]);
    } else if (page == PAGE_FX_ECHO && index == 1) {   /* ECHO's TIME: a note value */
        t[0] = 0; text_cat(t, grav_echo_time_name((uint32_t)value));
    } else if (page == PAGE_OUTPUT && SYNTH_IS_DRUM(track_sel) && index == 2) {
        t[0] = 0; text_cat(t, value ? "ON" : "OFF");
    } else if ((page == PAGE_OSC && index == 0u && SYNTH_IS_DRUM(track_sel)) ||
               (page == PAGE_OUTPUT && index == 0 && !SYNTH_IS_DRUM(track_sel))) {
        const int32_t half = value - 50, a = half < 0 ? -half : half;
        t[0] = half < 0 ? '-' : '+';
        int_text(a / 2, t + 1);
        if (a & 1)
            text_cat(t, ".5");
    } else if (page == PAGE_MOD && index == 2u) {
        t[0] = 0;
        text_cat(t, LFO_DEST_NAME[lfo_destination(value)]);
    } else
        int_text(value, t);
}

static void sound_param_turn(uint32_t page, uint32_t index, int32_t e)
{
    const uint8_t sound = sound_revision[track_sel];
    grav_controls_t c = set.controls[track_sel];
    if (page == PAGE_SOUND) {
        grav_control_info_t i;
        if (!knob_info(*track_engine(track_sel), ui.sound_page[track_sel] - 1u, index, &i)) return;
        if (grav_controls_fm(*track_engine(track_sel)) && !(c.flags & GRAV_CUSTOM_FM))
            grav_fm_patch(*track_engine(track_sel), (uint32_t)osc_params[track_sel][2], c.value);
        int32_t old = grav_control_read(&c, &i);
        if (old == GRAV_AUTO) old = i.kind == GC_BOOL ? (e > 0 ? 0 : 1) : i.kind == GC_STEP ? (e > 0 ? -1 : i.max + 1) :
                                    e > 0 || i.kind != GC_AUTO ? 50 : 0;   /* (1.7: left from AUTO it stays AUTO: a detent too many on the
                                                               * way there made it 49. A +- one: AUTO is its middle) */
        int32_t value = clamp(old + e, i.kind < GC_FM ? -1 : 0, i.max);
        grav_control_write(&c, &i, value < 0 ? GRAV_AUTO : (uint32_t)value);
    } else if (page == PAGE_CLICK) {   /* (0.60) a drum's CLICK, COLOR; 0.61 a snare's BODY, HI HAT's CLEAN */
        if (param_value(PAGE_CLICK, index) < 0) return;
        if (index == 2u)
            osc_params[track_sel][2] = clamp_percent(osc_params[track_sel][2] + e);
        else {
            uint8_t *v = index ? &c.tune : &c.aux;
            *v = (uint8_t)clamp_percent(*v + e);
        }
    } else if (SYNTH_IS_DRUM(track_sel)) {
        if (index == 0) c.level = (uint8_t)clamp_percent(c.level + e);
        else if (index == 1) c.accent = (uint8_t)clamp_percent(c.accent + e);
        else if (e > 0) c.flags |= GRAV_DRUM_HOLD;
        else c.flags &= ~GRAV_DRUM_HOLD;
    } else {
        uint8_t *v = index == 0 ? &c.tune : index == 1 ? &c.level : &c.aux;
        *v = (uint8_t)clamp_percent(*v + e);
    }
    const uint32_t f = plat_lock();
    if (sound == sound_revision[track_sel])  /* (1.16: a pattern's own sound came in meanwhile: that one stays) */
        set.controls[track_sel] = c;
    plat_unlock(f);
    ui.preset_edited |= (uint8_t)(1u << track_sel);   /* (0.27: its preset's name kept, marked *) */
    set_dirty = 1;
    char t[12]; param_text(page, index, param_value(page, index), t);
    app_say(param_name(page, index), t);
}

/* the ARP pages' knobs: the selected synth track's arp, its sound's (marked * as its other edits) */
static void arp_turn(uint32_t page, uint32_t index, int32_t e)
{
    const uint32_t t = track_sel;
    if (SYNTH_IS_DRUM(t)) {
        app_say("ARP", "S1-S4 ONLY");
        return;
    }
    grav_controls_t c = set.controls[t];
    uint32_t mode = c.arp[0] & 7u, octaves = c.arp[0] >> 3 & 3u, hold = c.arp[0] >> 5 & 1u;
    uint32_t rate = arp_rate(t), gate = arp_gate(t);
    if (page == PAGE_ARP) {
        if (index == 0u)
            mode = (uint32_t)clamp((int32_t)mode + e, 0, SEQ_ARP_MODES - 1);
        else if (index == 1u)
            rate = (uint32_t)clamp((int32_t)rate + e, 0, GRAV_ECHO_TIMES - 1);
        else
            octaves = (uint32_t)clamp((int32_t)octaves + e, 0, 3);
    } else if (index == 0u)
        gate = (uint32_t)clamp((int32_t)gate + e, 5, 100);
    else if (index == 1u)
        hold = e > 0;
    else
        return;
    c.arp[0] = (uint8_t)(mode | octaves << 3 | hold << 5);
    c.arp[1] = (uint8_t)(rate + 1u);
    c.arp[2] = (uint8_t)gate;
    if (memcmp(c.arp, set.controls[t].arp, sizeof c.arp)) {
        const uint32_t f = plat_lock();
        memcpy(set.controls[t].arp, c.arp, sizeof c.arp);
        plat_unlock(f);
        ui.preset_edited |= (uint8_t)(1u << t);
        set_dirty = 1;
    }
    char v[12];
    v[0] = 0;
    if (page == PAGE_ARP && index == 0u)
        text_cat(v, ARP_MODE_NAME[mode]);
    else if (page == PAGE_ARP && index == 1u)
        text_cat(v, grav_echo_time_name(rate));
    else if (page == PAGE_ARP)
        int_text((int32_t)octaves + 1, v);
    else if (index == 0u) {
        int_text((int32_t)gate, v);
        text_cat(v, "%");
    } else
        text_cat(v, hold ? "ON" : "OFF");
    app_say(PARAM_NAME[page][index], v);
}

/* TAPE's K1: QUALITY, from DIGITAL to DIRTY TAPE (Beads' media) */
static void quality_turn(int32_t e)
{
    int32_t q = clamp(fx_quality + e, 0, GRAV_FX_QUALITIES - 1);
    if (q != fx_quality) {
        fx_quality = q;
        set_dirty = 1;
    }
    app_say("QUALITY", QUALITY_NAME[fx_quality]);
}

static int fx_wanted(void)               /* the effect on: HALL's AMOUNT or ECHO's up */
{
    return fx_params[FX_HALL] > 0 || fx_params[FX_ECHO] > 0 || (master_color[0] && master_color[2]) ||
           (bus_knob[BUS_GLUE] && bus_knob[BUS_MIX]) || bus_eq_on();
}
