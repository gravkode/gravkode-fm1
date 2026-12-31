/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The screen drawn whole, the UI's start, what changed since the last frame, and each page's own redraws (SEQ's,
 * the mixer's, FX's, ARP's).
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static void draw(void)
{
    draw_header();
    draw_page();
    draw_bottom();
}

void app_ui_init(void)
{
    ui.step_held = -1;                       /* the sequencer's: nothing held, a new step plays C4 at 100 */
    ui.roll_lo = 0xFF;
    ui.last_n = 1;
    for (uint32_t k = 0; k < SEQ_NOTES; k++)
        ui.last_chord[k] = 60;
    ui.last_vel = 100;
    ui.shown_step = -2;
    touch_on(1);                             /* velocity and pressure: the keys' readings on */
    palette_set(theme_palette());            /* GLO's SCREEN: the theme chosen (the start set the app's) */
    mono_set();
    pb.open = 0;                             /* no presets' browser at the start */
    memset(&phones, 0, sizeof phones);       /* (1.10: the simulator's restart) */
    ui.logo = plat_ms() < LOGO_MS;           /* the logo kept a while; else the page at once */
    if (!ui.logo)
        lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = 1;
    if (preset_import_failed) app_say("PRESET IMPORT FAILED", "REBOOT TO RETRY");
    if (beside_gone) {                       /* (1.10) the banks and pictures beside the image (beside.c): said past the logo */
        app_say("SOUNDS NOT HERE", "INSTALL AGAIN");
        ui.msg_until = plat_ms() + LOGO_MS + 6000u;
    }
}

/* what the header, the bottom band and the lists show, changed (DEBUG's numbers, the tempo,
 * PLAY or STOP) or gone (the presets' browser 3 s after its last turn, the tracks' list): all of it redrawn; the
 * load, MIDI in, the volume, a message over: the bottom band alone */
static void frame_changes(uint32_t now, uint32_t pct)
{
    static uint32_t last_pct, last_midi;
    static uint8_t seen;
    /* Dial tiles handle their own highlight expiry in animate_dials. */
    if (now - ui.cpu_at >= 500u) {           /* the load, twice a second */
        ui.cpu_at = now;
        plat_audio_debug_t audio;
        plat_audio_debug(&audio);
        const uint32_t peak = audio.budget_us ? audio.peak_us * 100u / audio.budget_us : 0;
        const uint32_t shed = grav_debug.shed;
        const uint32_t xruns = plat_xruns() - ui.debug_xruns_base;
        if (plat_cpu_pct() != ui.cpu || xruns != ui.xruns || peak != ui.peak_pct || shed != ui.shed) {
            ui.cpu = plat_cpu_pct();
            ui.xruns = xruns;
            ui.peak_pct = peak;
            ui.shed = shed;
            ui.redraw_band = 1;
        }
    }
    if (active_page == PAGE_DEBUG && now - ui.debug_at >= 250u) {
        ui.debug_at = now;
        ui.redraw = 1;
    }
    if (midi_count != last_midi) {
        last_midi = midi_count;
        ui.redraw_band = 1;
    }
    if (pct != last_pct || (ui.msg_until && now >= ui.msg_until)) {
        if (pct != last_pct && seen)
            ui.vol_at = now ? now : 1u;      /* (SEQ's band: the volume a moment) */
        seen = 1;
        last_pct = pct;
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw_band = 1;
    }
    if (seq_bpm_off(&seq, ui.shown_bpm) || seq.ext != ui.shown_ext) {   /* the tempo: TEMPO turned, or a clock in's
                                              * (over 0.6 from the one shown: a clock near a half flickered) */
        ui.shown_bpm = seq_bpm(&seq);
        ui.shown_ext = seq.ext;
        int_text((int32_t)ui.shown_bpm, ui.bpm_text);
        ui.redraw = 1;
    }
    if (pb.open && now >= pb.until)
        pb_close();
    if (ui.tracks_until && now >= ui.tracks_until) {
        ui.tracks_until = 0;
        ui.redraw = 1;
    }
    clear_follow();                          /* (1.13) */
    if (seq.playing != ui.shown_playing) {   /* PLAY or STOP: the header's (every page's), SEQ's bottom band */
        ui.shown_playing = seq.playing;
        ui.redraw = 1;
    }
}

/* SEQ's page: HOME's terricons while they move; step mode's grid when a step moves, and while it plays its
 * flashes and cursor; at an adaptive rate, not under a list. The count-in's beats to
 * come (4 .. 1, in the bottom band); the volume's moment over */
static void seq_frame(uint32_t now)
{
    if (!ui.step_mode) {                     /* (0.28: a sky moves on its own, 20 frames a second while all is quiet) */
        if (now - ui.grid_at >= frame_ms() && (levels_update(now) || now - ui.grid_at >= 50u))
            ui.redraw_grid = 1;
    } else {
        ui.level_at = now;
        if (seq.step[track_sel] != ui.shown_step) {
            ui.shown_step = seq.step[track_sel];
            ui.redraw_grid = 1;
        }
        if (seq.playing && now - ui.grid_at >= frame_ms())
            ui.redraw_grid = 1;
    }
    if (list_open() || ui.splash_until)
        ui.redraw_grid = 0;
    {
        const uint32_t c = seq.count_in, n = !seq.playing ? 0u : c >= 16u ? 4u : c ? 4u - (15u - c) / 4u :
                           seq.start_due ? 1u : 0u;
        if (n != ui.shown_count) {
            ui.shown_count = (uint8_t)n;
            ui.redraw = 1;
        }
    }
    if (ui.vol_at && now - ui.vol_at >= 1300u) {
        ui.vol_at = 0;
        ui.redraw_band = 1;
    }
}

/* the mixer's meters: up at once, falling back over 0.6 s; redrawn while they move */
static void mixer_frame(uint32_t now)
{
    if (now - ui.grid_at < frame_ms())
        return;
    int moving = 0;
    const uint32_t fall = (now - ui.grid_at) * 256u / 600u;
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        const uint32_t target = meter_of(grav_track_peak[t]);
        uint32_t m = ui.meter[t] > fall ? ui.meter[t] - fall : 0u;
        if (target > m)
            m = target;
        moving |= m != ui.meter[t] || m;
        ui.meter[t] = (uint16_t)m;
        if (target >= ui.peak_hold[t]) {
            ui.peak_hold[t] = (uint16_t)target;
            ui.peak_at[t] = now;
        } else if (now - ui.peak_at[t] >= 550u) {
            const uint32_t peak = ui.peak_hold[t];
            ui.peak_hold[t] = peak > m + fall ? (uint16_t)(peak - fall) : (uint16_t)m;
            moving |= peak != ui.peak_hold[t];
        }
    }
    if (IS_SC_PAGE(active_page)) {
        static uint8_t shown[SYNTH_TRACKS];
        for (unsigned t = 0; t < SYNTH_TRACKS; ++t) {
            uint8_t db = grav_reduction[t];
            moving |= shown[t] != db;
            shown[t] = db;
        }
    }
    if (moving && !(list_open() || ui.splash_until))
        ui.redraw_grid = 1;
    else
        ui.grid_at = now;                    /* (still: the next fall from now) */
}

/* the effect's pages: the lake redrawn while its water or its terricons move (adaptive rate), once more as all stills; not under a list */
static void fx_frame(uint32_t now)
{
    if (now - ui.grid_at < frame_ms() || list_open() || ui.splash_until)
        return;
    if (active_page == PAGE_MASTER) {
        ui.redraw_grid = 1;
        return;
    }
    if (IS_BUS_PAGE(active_page)) {          /* (1.4) */
        ui.redraw_grid |= bus_moving();
        return;
    }
    const int moving = levels_update(now) | lake_moving(now);
    if (moving || lake.shown)
        ui.redraw_grid = 1;
    lake.shown = (uint8_t)moving;
}

/* the ARP pages: the ladder redrawn when the arp plays a note or its notes change (and as its flash fades);
 * the band when the notes held or HOLD's keeping change */
static void arp_frame(uint32_t now)
{
    if (now - ui.grid_at < frame_ms() || list_open() || ui.splash_until)
        return;
    const seq_arp_t *a = arp_of(track_sel);
    uint32_t sig = a->played * 977u + a->n * 31u + a->pos + arp_mode(track_sel) * 7919u;
    for (uint32_t i = 0; i < a->n && i < SEQ_ARP_NOTES; i++)
        sig = sig * 131u + a->note[i];
    if (IS_VARY_PAGE(active_page))           /* (1.2: its steps, as they play and change) */
        sig = (uint32_t)(seq.playing ? seq.step[track_sel] : -1) * 131u + seq.hits[track_sel] * 977u + seq.edits +
              euclid_value(EU_STEPS) * 7919u;
    if (active_page == PAGE_KEYS)            /* (1.12: the keys held, what they are) */
        sig = ui.key_on * 31u + set.scale * 7919u + set.chord_12 * 977u + set.chord_34 * 131071u + (uint32_t)(set.octave + 8) +
              (uint32_t)ui.last_key * 65537u;
    const uint8_t band = active_page == PAGE_KEYS ? (uint8_t)(chord_short(track_sel) | (scale_type() != 0u) << 1) :
                         IS_VARY_PAGE(active_page) ? (uint8_t)(vary_on(VARY_RANDOM) | vary_on(VARY_EUCLID) << 1) : (uint8_t)(a->n | a->latched << 4);
    if (band != ui.arp_band) {
        ui.arp_band = band;
        ui.redraw = 1;
    }
    if (sig != ui.arp_sig) {
        ui.arp_sig = sig;
        ui.arp_at = now;
        ui.redraw_grid = 1;
    } else if (now - ui.arp_at < 300u)
        ui.redraw_grid = 1;
}
