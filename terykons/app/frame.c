/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* A frame (app_frame) and the DEBUG figures over SysEx.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* a frame: the input, the patterns, the presets, the screen reader; then whatever changed drawn, the least that
 * shows it: everything, SEQ's or the mixer's strip, a knob's tile, or a live icon's area */
static void frame(void)
{
    static int last_batt = -2;
    const uint32_t now = plat_ms(), pct = plat_master() * 100u / 4096u;
    const int batt = plat_battery();
    if (batt != last_batt) {
        last_batt = batt;
        ui.redraw = 1;
    }
    link_poll(now);                           /* (1.6) */
    pown_names();                             /* (1.3: a pattern's own sounds just in: their names and pages) */
    input();
    if (now - ui.fps_at >= 1000u) {
        const uint32_t dt = now - ui.fps_at;
        ui.fps = (ui.frames * 1000u + dt / 2u) / dt;
        ui.frames = 0;
        ui.fps_at = now;
    }
    patterns();
    settings_save();                         /* (1.3: SAVE's, if they had to wait) */
    settings_autosave(now);                  /* (0.77) stopped a moment: the settings kept */
    if (song_cued())                         /* (1.5: they used the room of the song's row waiting) */
        pattern_stage();
    step_sounds_update();                    /* the steps' sounds ready, the one held heard */
    sound_hear();
    if (pb.open && pb.step) {                /* (the steps let go: their browser closes) */
        uint8_t held[SEQ_PAGE];
        if (!steps_held(held))
            pb_close();
    }
    if (undo_of >= 0 && undo_of != (int8_t)seq.pattern) { /* another pattern playing: nothing to undo */
        undo_of = -1;
        ui.rec_kept = 0;                     /* (0.63: and a take going on keeps the new one at its next change;
                                              * it kept none, REC not pressed again, and there was no UNDO) */
    }
    presets_poll();
    files_poll(now);
    speak();
    bt_changes();                              /* (0.63: Bluetooth's link as it changes) */
    phones_changes();                          /* (1.10: the headphones') */
    midi_ports();                              /* (1.6.1: a computer gone: its notes let go) */
    link_changes();                            /* (1.6: Ableton Link's) */
    frame_changes(now, pct);
    lake_listen(now);                        /* (0.33: the effect's levels, every frame) */
    if (active_page == PAGE_HOME)
        seq_frame(now);
    else if (IS_MIXER_PAGE(active_page))
        mixer_frame(now);
    else if (IS_FX_PAGE(active_page))
        fx_frame(now);
    else if (IS_ARP_PAGE(active_page))
        arp_frame(now);
    if (ui.splash_until && now >= ui.splash_until) {
        ui.splash_until = 0;
        ui.redraw = 1;
    }
    if (ui.logo) {                           /* the logo at power-on: the FM-1 plays meanwhile, nothing drawn
                                              * over it until LOGO_MS since it started, or a key, button or knob */
        int touched = ui.keys || ui.btn;
        for (uint32_t i = 0; i < NE; i++)
            touched |= ui.turned_at[i] != 0u;
        if (now < LOGO_MS && !touched)
            return;
        ui.logo = 0;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.redraw = 1;
    }
    if (ui.show && !seq.playing)             /* the show: over once stopped */
        show_end();
    if (ui.show_clear) {
        ui.show_clear = 0;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.redraw = 1;
    }
    if (!ui.show && show_due(now))
        show_begin(now);
    if (ui.show) {                           /* (the page's own drawing waits) */
        show_track(now);
        ui.redraw = ui.redraw_grid = 0;
        if (now - sh.frame_at >= frame_ms()) {
            sh.frame_at = now;
            draw_show_frame(now);
            ui.frames++;
        }
        return;
    }
    ui.drawing = 1;                          /* (1.7: PLAY and the keys between its strips: input_urgent) */
    if (ui.redraw_band && (list_open() || ui.splash_until))   /* (a list or the splash over the band: the whole) */
        ui.redraw = 1;
    if (ui.redraw) {
        ui.redraw = 0;
        ui.redraw_grid = 0;
        ui.redraw_band = 0;
        ui.grid_at = ui.drawn_at = now;
        ui.curve_dirty = 0;
        ui.urgent = 0;
        draw();
        ui.live_at = now;
    } else if (ui.urgent && animate_dials(now)) {
        /* A fresh value takes priority over its caption and background. */
    } else if (ui.curve_dirty && curve_page() && !list_open() && !ui.splash_until) {
        ui.curve_dirty = 0;
        cv_begin(240, 43, C_BLACK);
        draw_curve(0);
        cv_blit(0, 79);
    } else if (ui.redraw_band) {
        ui.redraw_band = 0;
        ui.band_frames++;
        draw_bottom();
    } else if (active_page == PAGE_LIVE && !list_open() && !ui.splash_until &&
               (int32_t)(now - perf.at) >= (int32_t)frame_ms() && (seq.playing || perf.cart != perf.knob[0] * 2 || now - ui.idle_at < 550u)) {
        cv_begin(240, 76, C_BLACK);
        perf_landscape(0);
        cv_blit(0, 56);
        if (perf_hot != perf_turned())
            ui.redraw = 1;
    } else if (ui.dial_dirty && now - ui.grid_at < 80u && animate_dials(now)) {
        /* Give a moving knob a turn before the next decorative frame. */
    } else if (ui.redraw_grid) {
        ui.redraw_grid = 0;
        ui.grid_at = ui.grid_alone_at = now;
        ui.grid_frames++;
        draw_seq_grid();
    } else if (animate_dials(now)) {
        /* (a knob's tile alone) */
    } else if (ui.live_w && now - ui.live_at >= frame_ms()) {
        ui.live_at = now;                    /* (the icon alive: its area alone) */
        ui.live_frames++;
        draw_live();
    } else return;
    ui.frames++;
    if (ui.turn_pending && !ui.urgent) {
        ui.turn_ms = plat_ms() - ui.turn_at;
        if (ui.turn_ms > ui.turn_max) ui.turn_max = ui.turn_ms;
        ui.turn_pending = 0;
    }
}

void app_frame(void)
{
    frame();
    ui.drawing = 0;
}

/* F0 7D 47 44 F7 ("GD"): version 1, then 22 unsigned words, five 7-bit bytes each.
 * Read-only companion to DEBUG, so automated hardware checks need no framebuffer allocation. */
int app_sysex(const uint8_t *p, uint32_t n)
{
    if (n != 3 || p[0] != 0x7d || p[1] != 0x47 || (p[2] != 0x44 && p[2] != 0x55))
        return 0;
    grav_debug_t d;
    plat_audio_debug_t a;
    uint32_t f = plat_lock();
    d = grav_debug;
    plat_unlock(f);
    plat_audio_debug(&a);
    uint32_t on = 0, error = 0, bad = 0, stack = 0;
#if FM1B_CPU2
    on = (uint32_t)plat_cpu2_on();
    error = (uint32_t)plat_cpu2_gave_up();
    bad = plat_cpu2_bad();
    stack = plat_cpu2_stack();
#endif
    const uint32_t values[] = {
        grav_dual_core, on, error, d.voice_us[0], d.voice_us[1], d.fx_us, d.wait_us,
        plat_cpu_pct(), a.last_us, a.peak_us, a.budget_us, a.overloads,
        plat_xruns() - ui.debug_xruns_base, d.active, d.masks[0], d.masks[1],
        d.jobs, d.steals, d.shed, synth_queue_overflows, bad, stack
    };
    uint8_t frame[6 + sizeof(values) / sizeof(values[0]) * 5];
    /* GU is separate so GD clients keep their original wire format. */
    const uint32_t screen[] = {ui.fps, ui.turn_ms, ui.turn_max, ui.dial_frames, ui.grid_frames};
    const uint32_t *src = p[2] == 0x55 ? screen : values;
    const uint32_t words = (p[2] == 0x55 ? sizeof screen : sizeof values) / sizeof *src;
    uint32_t k = 0;
    frame[k++] = 0xf0; frame[k++] = 0x7d; frame[k++] = 0x47; frame[k++] = p[2]; frame[k++] = 1;
    for (uint32_t i = 0; i < words; ++i)
        for (uint32_t shift = 0; shift < 35; shift += 7)
            frame[k++] = (uint8_t)((src[i] >> shift) & 0x7f);
    frame[k++] = 0xf7;
    plat_sysex_send(frame, k);
    return 1;
}
