/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The simulator's side (PLAT_HOST): a reboot, its commands (the tests' scripts) and what they
 * expect.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

#ifdef PLAT_HOST
static uint32_t sim_stall_end;             /* (plat_host.c's, after this: the main loop held until then, "busy") */
void app_host_reboot(void)
{
    memset(&ui, 0, sizeof ui);
    track_sel = 0;
    active_page = home_page = PAGE_HOME;
    glo_page = PAGE_GLO;
    fx_page = PAGE_FX_HALL;
    memset(seq_midi_sent, 0, sizeof seq_midi_sent);   /* (every track's) */
    seq_midi_owed = 0;
    memset(&chain, 0, sizeof chain);         /* (0.41: a chain is RAM's, gone at power-off) */
    files_restart = 0;                       /* (0.64: the settings in, the restart done: RAM's, as on the FM-1;
                                              * kept, the simulator restarted again at every stop) */
}

static settings_t legacy_harmonics(void)   /* the settings captured, the drums' third OSC byte as an older Terykons
                                           * saved it (0.60 and before: Plaits' HARMONICS, the kit's) */
{
    settings_t s = set;
    for (uint32_t d = 0; d < SYNTH_D_TRACKS; d++)
        s.drum_osc[d][2] = DRUM_OSC[d][2];
    return s;
}

/* (1.3) the selected track's part is not the song's now: the pattern's, or a tail still has the one's before */
static int pown_kept(uint32_t part) { return ((pown.on | (pown.due >> track_sel & 1u ? pown.apply : 0u)) & part) != 0; }

int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)a; (void)b; (void)c; (void)d;
    if (!strcmp(cmd, "audition")) {   /* deterministic bank audition on S1 or D1 */
        unsigned t = atoi(a), engine = atoi(b);
        int id = atoi(c);
        if ((t != 0 && t != SYNTH_S_TRACKS) || engine >= GRAV_ENGINE_ALL ||
            !preset_title(&user_presets, engine, SYNTH_IS_DRUM(t), id))
            return 0;
        preset_apply(t, engine, id);
        return 1;
    }
    if (!strcmp(cmd, "grid")) {              /* (1.7) the pattern on the screen, each track's steps on (docs/tools/lesson.py) */
        printf("  grid: P%u", seq.pattern + 1u);
        for (uint32_t t = 0; t < SEQ_TRACKS; t++) {
            printf(" %s=", TRACK_NAME[t]);
            for (uint32_t i = 0, n = 0; i < seq.pat.track[t].length; i++)
                if (seq.pat.track[t].step[i].on)
                    printf(n++ ? ",%u" : "%u", i + 1u);
        }
        printf("\n");
        return 1;
    }
    if (!strcmp(cmd, "busy")) {              /* (1.15) busy MS: the main loop drawing so long, as a heavy pattern's frame:
                                              * the sound goes on, the notes from MIDI wait to be written */
        sim_stall_end = plat_ms() + (uint32_t)atoi(a);
        return 1;
    }
    if (!strcmp(cmd, "preset_fail")) { preset_store_test_fail(atoi(a)); return 1; }
    if (!strcmp(cmd, "link_set")) {          /* (1.6) link_set ON OVER: GLO's LINK, its knobs' choices at once */
        link.r.on = (uint8_t)atoi(a);
        link.r.net = (uint8_t)atoi(b);
        link_changed();
        link_apply();
        return 1;
    }
    if (!strcmp(cmd, "soundpage")) { sound_activate((uint32_t)atoi(a)); return 1; }
    if (!strcmp(cmd, "redraw")) {            /* the whole screen drawn anew (a part drawn alone, compared) */
        ui.redraw = 1;
        return 1;
    }
    if (!strcmp(cmd, "say")) {               /* a moment's message, as app_say gives one (the bands' tests):
                                              * say FIRST|SECOND */
        char m[64] = {0};
        const char *l = strstr(plat_host_line, "say ");
        if (l) {
            strncpy(m, l + 4, sizeof m - 1);
            m[strcspn(m, "\r\n")] = 0;
        }
        char *bar = strchr(m, '|');
        if (bar) *bar++ = 0;
        app_say(m, bar ? bar : "");
        return 1;
    }
#ifndef PLAT_WEB
    if (!strcmp(cmd, "demos_new")) {         /* (0.57) demos_new 1: from the next power-on with nothing saved, a new
                                              * FM-1 as it comes, the demos in 1..6 (0: as the tests start, none;
                                              * the page's emulator: always as the FM-1) */
        demos_new = (uint8_t)!!atoi(a);
        return 1;
    }
#endif
    if (!strcmp(cmd, "music_flash")) {       /* (1.8) music_flash 1: the factory music from the simulated flash, as an
                                              * FM-1 has it ("data FILE 0xF1000" puts it there); 0: as compiled in */
        music_flash = (uint8_t)!!atoi(a);
        return 1;
    }
    if (!strcmp(cmd, "splash")) {            /* the splash at power-on, as the FM-1 draws it (the pictures) */
        app_splash();
        return 1;
    }
    if (!strcmp(cmd, "theme")) {             /* THEME at once (the pictures): set.theme, the palette + 1 */
        set.theme = (uint8_t)clamp(atoi(a), 0, (int32_t)NPALETTES);
        palette_set(theme_palette());
        mono_set();
        ui.redraw = 1;
        return 1;
    }
    if (!strcmp(cmd, "sky")) {               /* HOME's sky at once (the pictures): 1 NIGHT, 3 DAY */
        set.sky = atoi(a) == SKY_DAY ? SKY_DAY : SKY_NIGHT;
        ui.redraw = 1;
        return 1;
    }
    if (!strcmp(cmd, "save_moddest")) {
        settings_capture();
        settings_t legacy = set;
        legacy.mod[2] = (uint8_t)clamp(atoi(a), 0, 100);
        plat_store_save(OBJ_SETTINGS, &legacy, SET_SIZE_036);   /* (as 0.36 saved it: one LFO for all, 0.37) */
        return 1;
    }
    if (!strcmp(cmd, "debug_overload")) {
        app_overload();
        return 1;
    }
    if (!strcmp(cmd, "save017")) {           /* the flash as 0.17 left it: the pattern in OBJ_SEQ and OBJ_DRUMS (with the
                                              * tempo), the settings without one, no bank */
        settings_t s;
        settings_capture();
        s = legacy_harmonics();
        seq.pat.bpm = seq.bpm;
        plat_store_save(OBJ_SETTINGS, &s, SET_SIZE_017);
        plat_store_save(OBJ_SEQ, seq_record_of(&seq.pat), sizeof(seq_record_t));
        plat_store_save(OBJ_DRUMS, seq_drum_record_of(&seq.pat), sizeof(seq_drum_record_t));
        for (uint32_t off = BANK_LO; off < BANK_HI; off += 0x1000u)
            plat_data_erase(off);
        return 1;
    }
    if (!strcmp(cmd, "save025")) {           /* the settings as 0.21..0.25 saved them: no mixer */
        settings_capture();
        plat_store_save(OBJ_SETTINGS, &set, SET_SIZE_025);
        return 1;
    }
    if (!strcmp(cmd, "save026")) {           /* the settings as 0.26 saved them: no faders */
        settings_capture();
        plat_store_save(OBJ_SETTINGS, &set, SET_SIZE_026);
        return 1;
    }
    if (!strcmp(cmd, "save012") || !strcmp(cmd, "save016") || !strcmp(cmd, "save018") || !strcmp(cmd, "save021")) {   /* the settings as 0.12,
                                                                                                * 0.16, 0.18 saved them */
        settings_t s;
        settings_capture();
        s = legacy_harmonics();
        plat_store_save(OBJ_SETTINGS, &s, !strcmp(cmd, "save012") ? SET_SIZE_012 :
                                            !strcmp(cmd, "save016") ? SET_SIZE_016 : !strcmp(cmd, "save018") ? SET_SIZE_018 : SET_SIZE_021);
        return 1;
    }
    if (!strcmp(cmd, "save060")) {           /* the settings as 0.59..0.60 saved them: the drums' HARMONICS where
                                              * BODY is now, drum_body 0 */
        settings_t s;
        settings_capture();
        s = legacy_harmonics();
        s.drum_body = 0;
        plat_store_save(OBJ_SETTINGS, &s, sizeof s);
        return 1;
    }
    if (!strcmp(cmd, "save070")) {           /* (0.71) the settings as 0.62..0.70 saved them: no CHARACTER, no SUB */
        settings_capture();
        plat_store_save(OBJ_SETTINGS, &set, SET_SIZE_070);
        return 1;
    }
    if (!strcmp(cmd, "save051")) {           /* the settings as 0.44..0.51 saved them: no filters */
        settings_capture();
        plat_store_save(OBJ_SETTINGS, &set, SET_SIZE_051);
        return 1;
    }
    if (!strcmp(cmd, "save043")) {           /* the settings as 0.43 saved them: no SHOW */
        settings_capture();
        plat_store_save(OBJ_SETTINGS, &set, SET_SIZE_043);
        return 1;
    }
    if (!strcmp(cmd, "save042")) {           /* the settings as 0.39..0.42 saved them: no pans */
        settings_capture();
        plat_store_save(OBJ_SETTINGS, &set, SET_SIZE_042);
        return 1;
    }
    if (!strcmp(cmd, "save038")) {           /* the settings as 0.37..0.38 saved them: no MIDI page's */
        settings_capture();
        plat_store_save(OBJ_SETTINGS, &set, SET_SIZE_037);
        return 1;
    }
    if (!strcmp(cmd, "save036")) {           /* the settings as 0.36 saved them: one envelope for every track
                                              * (ATTACK DECAY RELEASE), one LFO */
        settings_capture();
        settings_t legacy = set;
        legacy.env[0] = (uint8_t)clamp(atoi(a), 0, 100);
        legacy.env[1] = (uint8_t)clamp(atoi(b), 0, 100);
        legacy.env[2] = (uint8_t)clamp(atoi(c), 0, 100);
        plat_store_save(OBJ_SETTINGS, &legacy, SET_SIZE_036);
        return 1;
    }
    if (!strcmp(cmd, "save031")) {           /* the settings as 0.31 saved them: Beads' knobs at rest, its
                                              * REVERB at a and DRY/WET at b */
        static const uint8_t BEADS[FX_N] = {75, 30, 65, 50, 50, 30, 0, 0};
        settings_t s;
        settings_capture();
        s = set;
        memcpy(s.fx, BEADS, sizeof BEADS);
        s.fx[FX_OLD_REVERB] = (uint8_t)clamp(atoi(a), 0, 100);
        s.fx[6] = (uint8_t)clamp(atoi(b), 0, 100);
        s.fx_layout = 0;
        plat_store_save(OBJ_SETTINGS, &s, sizeof s);
        return 1;
    }
    return 0;
}

int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "cpu"))           /* DEBUG's K3, and the choice as saved (app_cpu_396) */
        *got = set.cpu;
    else if (!strcmp(what, "cpu_saved"))
        *got = app_cpu_396();
    else if (!strcmp(what, "dual_core"))
        *got = (int)grav_dual_core;
    else if (!strcmp(what, "worker_jobs"))
        *got = (int)grav_debug.jobs;
    else if (!strcmp(what, "worker_voices"))
        *got = __builtin_popcount(grav_debug.masks[1]);
    else if (!strcmp(what, "worker_mask"))
        *got = (int)grav_debug.masks[1];
    else if (!strcmp(what, "fx_core"))       /* the core the effect ran on: 1 CPU1, a chunk behind the voices */
        *got = (int)grav_debug.fx_core;
    else if (!strcmp(what, "header_bpm"))    /* the tempo the header shows, and whether a clock in's (in colour) */
        *got = (int)ui.shown_bpm;
    else if (!strcmp(what, "header_ext"))
        *got = ui.shown_ext;
    else if (!strcmp(what, "pattern"))       /* the pattern playing, 0..15; the next (-1: none); unsaved edits */
        *got = seq.pattern;
    else if (!strcmp(what, "chain_n"))       /* the chain: its patterns, the one playing (-1: its first queued) */
        *got = chain.n;
    else if (!strcmp(what, "chain_pos"))
        *got = chain.pos;
    else if (!strcmp(what, "song_n"))        /* (1.5) the song: its rows, the cursor, playing, the row (-1: still to come) */
        *got = song.s.n;
    else if (!strcmp(what, "song_at"))
        *got = song.at;
    else if (!strcmp(what, "song_on"))
        *got = song.on;
    else if (!strcmp(what, "song_row"))
        *got = song.gone ? -1 : song.row;
    else if (!strcmp(what, "song_index"))    /* the row playing, or before the one to come; the row readied + 1 */
        *got = song.row;
    else if (!strcmp(what, "song_armed"))
        *got = song.armed;
    else if (!strcmp(what, "row_ready"))
        *got = seq.row_ready;
    else if (!strcmp(what, "song_rep"))
        *got = song.rep;
    else if (!strcmp(what, "song_stop"))
        *got = song.s.stop;
    else if (!strcmp(what, "song_rec"))
        *got = song.rec;
    else if (!strcmp(what, "song_dirty"))
        *got = song_dirty();
    else if (!strncmp(what, "song_pat", 8))  /* song_pat3: row 3's pattern; song_reps3, song_mute3 (rows from 0) */
        *got = song.s.row[atoi(what + 8) % (int)SONG_ROWS].pattern;
    else if (!strncmp(what, "song_reps", 9))
        *got = song.s.row[atoi(what + 9) % (int)SONG_ROWS].reps;
    else if (!strncmp(what, "song_mute", 9))
        *got = song.s.row[atoi(what + 9) % (int)SONG_ROWS].mute;
    else if (!strcmp(what, "seq_mute"))
        *got = seq.mute;
    else if (!strcmp(what, "clip"))          /* a copy to paste (1), its pattern (clip_from, -1 not known) */
        *got = bank_pattern(&bank, BANK_CLIP) != 0;
    else if (!strcmp(what, "ble_on"))        /* (0.63) GLO's BT: Bluetooth MIDI switched on */
        *got = set.ble == BLE_SET_ON;
    else if (!strcmp(what, "ble_is"))        /* its link: 0 off, 1 starting, 2 waiting, 3 linked, 4 connected, 5 failed */
        *got = (int)bt_link();
    else if (!strcmp(what, "beside_gone"))   /* (1.10) a region beside the image missing or wrong (beside.c) */
        *got = beside_gone;
    else if (!strcmp(what, "phones_pick"))   /* (1.10) GLO's BT AUDIO: K2's row; the rows; ECHO's end lent */
        *got = phones.pick;
    else if (!strcmp(what, "phones_rows"))
        *got = (int)phones_rows();
    else if (!strcmp(what, "phones_lent"))
        *got = phones.lent != 0;
    else if (!strcmp(what, "clip_from"))
        *got = clip_from;
    else if (!strcmp(what, "pattern_next"))
        *got = seq.next == SEQ_NO_PATTERN ? -1 : (int)seq.next;
    else if (!strcmp(what, "pattern_dirty"))
        *got = seq.edits != seq.saved;
    else if (!strcmp(what, "patterns_used"))  /* a bit for each pattern with a step on */
        *got = (int)patterns_used();
    else if (!strcmp(what, "bank_live"))     /* the bank's slots: patterns saved, free, to erase */
        *got = (int)bank_count(&bank, BANK_LIVE);
    else if (!strcmp(what, "bank_free"))
        *got = (int)bank_count(&bank, BANK_FREE);
    else if (!strcmp(what, "bank_stale"))
        *got = (int)bank_count(&bank, BANK_STALE);
    else if (!strcmp(what, "tune"))          /* the selected drum's TUNE; SHAPE's knobs (shape0..2) */
        *got = drum_tune[(track_sel - SYNTH_S_TRACKS) % SYNTH_D_TRACKS];
    else if (!strncmp(what, "shape", 5) && what[5] >= '0' && what[5] <= '2')
        *got = drum_shape[(track_sel - SYNTH_S_TRACKS) % SYNTH_D_TRACKS][what[5] - '0'];
    else if (!strcmp(what, "live_w"))        /* the live area's width (0: none), frames drawn alone; the splash */
        *got = ui.live_w;
    else if (!strcmp(what, "live_frames"))
        *got = (int)seen.live_frames;
    else if (!strcmp(what, "splash"))
        *got = ui.splash_until != 0;
    else if (!strncmp(what, "vgate", 5))     /* vgateN: voice N's note held (0..3 the synth tracks', 4..7 the drums') */
        *got = synth.voice[atoi(what + 5) % SYNTH_VOICES_MAX].gate;
    else if (!strcmp(what, "render_voices"))
        *got = (int)grav_debug.active;
    else if (!strcmp(what, "shed"))
        *got = (int)grav_debug.shed;
    else if (!strcmp(what, "steals"))
        *got = (int)grav_debug.steals;
    else if (!strcmp(what, "wave"))          /* the selected track's engine */
        *got = *track_engine(track_sel);
    else if (!strcmp(what, "preset"))
        *got = preset_id[track_sel];
    else if (!strcmp(what, "preset_dirty"))
        *got = preset_dirty;
    else if (!strcmp(what, "preset_seq"))
        *got = (int)user_presets.seq;
    else if (!strcmp(what, "preset_pending"))
        *got = user_presets.n_pending;
    else if (!strcmp(what, "sound_page"))
        *got = ui.sound_page[track_sel];
    else if (!strcmp(what, "sound_pages"))
        *got = (int)sound_pages();
    else if (!strcmp(what, "dial_frames"))
        *got = (int)ui.dial_frames;
    else if (!strcmp(what, "band_frames"))   /* the bottom band drawn alone (the load, MIDI in, the volume) */
        *got = (int)seen.band_frames;
    else if (!strcmp(what, "drawn_since"))   /* ms since the whole screen was drawn */
        *got = (int)(plat_ms() - seen.drawn_at);
    else if (!strcmp(what, "grid_frames"))   /* SEQ's strip drawn alone (as it plays), and since its last frame, ms */
        *got = (int)ui.grid_frames;
    else if (!strcmp(what, "grid_since"))
        *got = (int)(plat_ms() - seen.grid_alone_at);
    else if (!strcmp(what, "lake_drops"))     /* the lake's rings begun: drops, echoes, the tail's ripples */
        *got = (int)lake.drops;
    else if (!strcmp(what, "lake_echoes"))
        *got = (int)lake.echoes;
    else if (!strcmp(what, "lake_ripples"))
        *got = (int)lake.ripples;
    else if (!strncmp(what, "midi_ch", 7))   /* GLO's MIDI: a track's channel (0 OFF), IN, CLOCK */
        *got = set.midi_ch[atoi(what + 7) % SYNTH_TRACKS];
    else if (!strcmp(what, "midi_in"))
        *got = set.midi_in;
    else if (!strcmp(what, "held_tracks")) {   /* the tracks with a note held, a bit each */
        uint32_t m = 0;
        for (uint32_t i = 0; i < SYNTH_VOICES_MAX; i++)
            if (synth.voice_track[i] != SYNTH_NO_TRACK && synth.voice[i].gate)
                m |= 1u << synth.voice_track[i];
        *got = (int)m;
    }
    else if (!strcmp(what, "midi_clock"))
        *got = set.midi_clock;
    else if (!strcmp(what, "usb_audio"))     /* the ten channels (0.45: always 1); the loudest sample in the last
                                              * render's USB audio of a track (usb_trk<track>) or the mix (usb_mix its
                                              * left, usb_mixr its right, 0.43; -1: none) */
        *got = PLAT_USB_CH_ALL;
#if PLAT_USB_CH_ALL
    else if (!strcmp(what, "usb_side")) {   /* the mix's loudest left sample less its loudest right one */
        uint32_t run;
        const int16_t *b = plat_usb_ch(0, &run);
        int l = 0, r = 0;
        for (uint32_t i = 0; b && i < APP_BLOCK; i++) {
            const int x = b[i * GRAV_USB_CH], y = b[i * GRAV_USB_CH + 1];
            l = (x < 0 ? -x : x) > l ? (x < 0 ? -x : x) : l;
            r = (y < 0 ? -y : y) > r ? (y < 0 ? -y : y) : r;
        }
        *got = l - r;
    }
    else if (!strcmp(what, "usb_diff")) {   /* (0.62) the mix's largest left less right, sample by sample (WIDTH) */
        uint32_t run;
        const int16_t *b = plat_usb_ch(0, &run);
        int d = 0;
        for (uint32_t i = 0; b && i < APP_BLOCK; i++) {
            const int x = b[i * GRAV_USB_CH] - b[i * GRAV_USB_CH + 1];
            d = (x < 0 ? -x : x) > d ? (x < 0 ? -x : x) : d;
        }
        *got = d;
    }
    else if (!strncmp(what, "usb_trk", 7) || !strcmp(what, "usb_mix") || !strcmp(what, "usb_mixr")) {
        uint32_t run;
        const int16_t *b = plat_usb_ch(0, &run);
        const uint32_t c = what[4] == 'm' ? (what[7] == 'r' ? 1u : 0u) : 2u + (uint32_t)atoi(what + 7) % SYNTH_TRACKS;
        int peak = -1;
        if (b) {
            peak = 0;
            for (uint32_t i = 0; i < APP_BLOCK; i++) {
                const int v = b[i * GRAV_USB_CH + c];
                if ((v < 0 ? -v : v) > peak)
                    peak = v < 0 ? -v : v;
            }
        }
        *got = peak;
    }
#endif
    else if (!strcmp(what, "locks"))         /* the pattern's locks; the steps held; a step's lock
                                              * (lk<step>_<param>, -1 none); a knob heard locked (lkon<param>, -1) */
        *got = (int)seq.pat.nlocks;
    else if (!strcmp(what, "own_parts"))     /* (1.3) what the pattern playing has of its own: 1 SOUND, 2 MIXER,
                                              * 4 EFFECT, 8 TEMPO, 16 MASTER (1.7) */
        *got = (int)parts_own();
    else if (!strcmp(what, "own_due"))       /* the tracks still to take theirs (a tail), a bit each */
        *got = pown.due;
    else if (!strcmp(what, "patterns_own"))  /* the patterns with something of their own, a bit each */
        *got = (int)patterns_own();
    else if (!strcmp(what, "song_engine"))   /* the song's: the selected track's engine, VOL, VOICES; the tempo, HALL */
        *got = pown_kept(OWN_SOUND) ? pown.song.snd[track_sel].engine : *track_engine(track_sel);
    else if (!strcmp(what, "song_vol"))
        *got = pown_kept(OWN_MIX) ? pown.song.vol[track_sel] : set.vol[track_sel];
    else if (!strcmp(what, "song_voices"))
        *got = SYNTH_IS_DRUM(track_sel) ? 1 : pown_kept(OWN_SOUND) ? pown.song.voices[track_sel] : set.trk_voices[track_sel];
    else if (!strcmp(what, "song_bpm"))
        *got = (int)seq_song_bpm(&seq);
    else if (!strcmp(what, "song_hall"))
        *got = pown.fx_on ? pown.fx[0] : fx_params[0];
    else if (!strncmp(what, "master.", 7))   /* (1.7) MASTER's three knobs, then GLUE's and EQ's: as heard; song_master.N */
        *got = what[7] < '3' && !what[8] ? (int)master_color[what[7] - '0'] : (int)bus_knob[(uint32_t)atoi(what + 7) - 3u];
    else if (!strncmp(what, "song_master.", 12)) {
        uint8_t m[OWN_MASTER_N];
        pown_master_get(m);
        *got = pown_kept(OWN_MASTER) ? pown.song.master[atoi(what + 12)] : m[atoi(what + 12)];
    }
    else if (!strcmp(what, "bpm"))           /* (0.57) the song's tempo */
        *got = (int)seq.bpm;
    else if (!strcmp(what, "lock_held"))
        *got = (int)ui.lock_held;
    else if (!strcmp(what, "hint"))          /* SEQ's (1) or EDIT's (2) hint shown; 0 none */
        *got = (int)ui.hint;
    else if (!strncmp(what, "lkall", 5))     /* (0.62) the pattern's lock of knob N (on every step), -1 none */
        *got = seq_lock_get(&seq.pat, track_sel, SEQ_STEP_ALL, (uint32_t)atoi(what + 5));
    else if (!strncmp(what, "lkpat", 5)) {   /* (0.62) as the track plays: the pattern's lock of knob N, -1 none */
        const uint32_t p = (uint32_t)atoi(what + 5) % SEQ_LK_PARAMS;
        *got = lock_pat[track_sel].mask >> p & 1u ? (int)lock_pat[track_sel].val[p] : -1;
    } else if (!strcmp(what, "speed"))       /* (0.62) the selected track's step, in the song's 16ths */
        *got = (int)seq_track_div(&seq.pat, track_sel);
    else if (!strcmp(what, "sliding"))       /* (0.62) the selected track's locks gliding */
        *got = slide[track_sel].mask != 0u;
    else if (!strcmp(what, "width"))         /* (0.62) a synth track's WIDTH, -1 a drum's */
        *got = track_sel < SYNTH_S_TRACKS ? (int)set.width[track_sel] : -1;
    else if (!strcmp(what, "trk_vel"))       /* (0.62) a synth track's filter VEL */
        *got = track_sel < SYNTH_S_TRACKS ? (int)trk_vel[track_sel] : -1;
    else if (!strncmp(what, "load.", 5))     /* (0.62) track N's (0..7) render time, tenths of a % of a block's */
        *got = (int)(grav_track_load[(uint32_t)atoi(what + 5) % SYNTH_TRACKS] * 10.0f);
    else if (!strncmp(what, "lkon", 4))
        *got = (int)locked(track_sel, (uint32_t)atoi(what + 4) % SEQ_LK_PARAMS, -1);
    else if (!strncmp(what, "lk", 2) && strchr(what, '_'))
        *got = seq_lock_get(&seq.pat, track_sel, (uint32_t)atoi(what + 2) - 1u, (uint32_t)atoi(strchr(what, '_') + 1));
    else if (!strncmp(what, "micro", 5))     /* (1.2) the selected track's step N's (from 1) MICRO; its RATCHET */
        *got = seq_lock_time(&seq.pat, track_sel, (uint32_t)atoi(what + 5) - 1u, 0);
    else if (!strncmp(what, "ratchet", 7)) {
        uint32_t n;
        seq_lock_time(&seq.pat, track_sel, (uint32_t)atoi(what + 7) - 1u, &n);
        *got = (int)n;
    } else if (!strcmp(what, "fill"))        /* (1.2) a fill on */
        *got = seq.fill;
    else if (!strcmp(what, "steps_on"))      /* (1.11) the selected track's first 16 steps, a bit each */
        for (uint32_t i = *got = 0; i < SEQ_PAGE; i++) *got |= TRK.step[i].on << i;
    else if (!strcmp(what, "scale"))         /* (1.12) KEYS' SCALE, ROOT, the selected track's CHORD */
        *got = (int)scale_type();
    else if (!strcmp(what, "scale_root"))
        *got = (int)scale_root();
    else if (!strcmp(what, "chord"))
        *got = (int)chord_type(track_sel);
    else if (!strcmp(what, "held_n"))        /* the notes held on the selected track; heldN: the Nth of them, from 0 */
        *got = (int)synth.track[track_sel].held_n;
    else if (!strncmp(what, "held.", 5))
        *got = (uint32_t)atoi(what + 5) < synth.track[track_sel].held_n ? synth.track[track_sel].held[atoi(what + 5)] : -1;
    else if (!strcmp(what, "vchord")) {      /* the HARMONICS its voice begun last keeps, -1 the track's */
        const synth_track_t *k = &synth.track[track_sel];
        uint32_t v = k->first;
        for (uint32_t i = v; i < (uint32_t)k->first + k->count; i++)
            if (synth.voice[i].age > synth.voice[v].age)
                v = i;
        *got = (int)synth.voice[v].chord - 1;
    }
    else if (!strncmp(what, "euclid", 6))    /* (1.11) EUCLID's HITS, STEPS, ROTATE, ACCENT */
        *got = (int)euclid_value((uint32_t)atoi(what + 6) & 3u);
    else if (!strncmp(what, "random", 6))    /* (1.2) RANDOM's amounts 0..2, 3 its ROLL */
        *got = what[6] == '3' ? (int)rnd.roll : (int)random_amount((uint32_t)atoi(what + 6));
    else if (!strcmp(what, "track_sum")) {   /* (1.2) the selected track's steps and locks, summed */
        uint32_t h = 2166136261u;
        const uint8_t *p = (const uint8_t *)TRK.step;
        for (uint32_t i = 0; i < sizeof TRK.step; i++)
            h = (h ^ p[i]) * 16777619u;
        for (uint32_t i = 0; i < seq.pat.nlocks; i++)
            if (SEQ_LOCK_TRACK(seq.pat.lock[i].key) == track_sel)
                h = (h ^ seq.pat.lock[i].key ^ (uint32_t)seq.pat.lock[i].value << 16) * 16777619u;
        *got = (int)(h & 0x7FFFFFFFu);
    }
    else if (!strncmp(what, "arp_", 4)) {    /* the selected track's arp: its settings, notes held, played */
        const char *w = what + 4;
        *got = !strcmp(w, "mode") ? (int)arp_mode(track_sel) : !strcmp(w, "rate") ? (int)arp_rate(track_sel) :
               !strcmp(w, "oct") ? (int)arp_octaves(track_sel) : !strcmp(w, "gate") ? (int)arp_gate(track_sel) :
               !strcmp(w, "hold") ? (int)arp_hold(track_sel) : !strcmp(w, "held") ? (int)arp_of(track_sel)->n :
               !strcmp(w, "latched") ? (int)arp_of(track_sel)->latched :
               !strcmp(w, "played") ? (int)arp_of(track_sel)->played : -1;
    }
    else if (!strcmp(what, "lake_moving"))
        *got = lake_moving(plat_ms());
    else if (!strncmp(what, "param", 5))
        *got = (int)param_value(active_page, (uint32_t)atoi(what + 5) % 4u);
    else if (!strncmp(what, "own.", 4))      /* (0.76) the selected track's own value of knob N (SEQ_LK_*) */
        *got = (int)own_of(track_sel, (uint32_t)atoi(what + 4) % SEQ_LK_PARAMS, 0);
    else if (!strcmp(what, "bend"))          /* (0.76) its MIDI pitch bend, cents */
        *got = (int)(midi_bend[track_sel] * 100.0f + (midi_bend[track_sel] < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "pressure"))      /* (0.76) a synth track's pressure, 0..127 (-1 a drum's) */
        *got = SYNTH_IS_DRUM(track_sel) ? -1 : (int)(midi_pressure(track_sel) * 127.0f + 0.5f);
    else if (!strcmp(what, "sustain"))       /* (0.76) the channels whose sustain pedal is down, a bit each */
        *got = (int)midi_sus_ch;
    else if (!strcmp(what, "fm_custom"))
        *got = !!(set.controls[track_sel].flags & GRAV_CUSTOM_FM);
    else if (!strcmp(what, "controls_auto")) {   /* the selected track's extra controls all AUTO */
        *got = 1;
        for (uint32_t i = 0; i < GRAV_CONTROL_BYTES; i++)
            if (set.controls[track_sel].value[i] != GRAV_AUTO) *got = 0;
    } else if (!strncmp(what, "demo_at.", 8)) {   /* (0.57) demo N's (from 1) pattern, untouched, 0..15; -1 none */
        demos_find();
        *got = demo_at[(uint32_t)(atoi(what + 8) - 1) % FACTORY_N];
    } else if (!strcmp(what, "demos_loading"))   /* those still to put, a bit each, and one being written (65536) */
        *got = demo_want | demo_writing << 16;
    else if (!strcmp(what, "demo_pick"))     /* (1.7) what DEMOS' K1 loads: 0..5 a style's song, 6 the demos */
        *got = demo_pick;
    else if (!strncmp(what, "demo_old.", 9)) {   /* (1.7) the old demo N's pattern, untouched; -1 none */
        demos_find();
        *got = demo_old[(uint32_t)(atoi(what + 9) - 1) % DEMOS];
    }
    else if (!strcmp(what, "undo"))          /* a pattern to undo to (its number), -1 none */
        *got = undo_of;
    else if (!strcmp(what, "undo_sound"))    /* (a preset chosen last: HOME + SEQ swaps the sound it replaced) */
        *got = undo_sound;
    else if (!strcmp(what, "clear_shown"))   /* (1.13) CLEAR's screen: 0 none, 1 cleared, 2 the sound too */
        *got = ui.clear_until ? 1 + clr.sound : 0;
    else if (!strcmp(what, "track_new"))     /* the selected track's sound, LENGTH ... as on a new FM-1 */
        *got = !clear_new(1u << track_sel, 0, 0);
    else if (!strcmp(what, "all_new"))       /* the eight sounds and the mixer */
        *got = !clear_new(0xFFu, 1, 0);
    else if (!strcmp(what, "track_empty"))   /* no step, no lock on the selected track */
        *got = seq_track_empty(&seq.pat, track_sel);
    else if (!strcmp(what, "confirm"))       /* PASTE asking: the button's (plat.h), 0 none */
        *got = ui.confirm;
    else if (!strcmp(what, "clip_track"))    /* (0.77) the track copied with the copy, -1 the whole pattern */
        *got = clip_track;
    else if (!strcmp(what, "step_clip"))     /* (0.77) a step copied: its locks' count, -1 none */
        *got = step_clip.have ? __builtin_popcount(step_clip.mask) : -1;
    else if (!strcmp(what, "set_dirty"))     /* (0.77) the settings changed, not saved */
        *got = set_dirty;
    else if (!strcmp(what, "autosaves"))     /* (0.77) the settings saved by themselves since power-on */
        *got = (int)seen.autosaves;
    else if (!strncmp(what, "sound_lock.", 11)) {   /* step N's sound (from 1): its id, -1 none */
        *got = seq_lock_sound(&seq.pat, track_sel, (uint32_t)atoi(what + 11) - 1u, 0);
    } else if (!strncmp(what, "sound_lock_engine.", 18)) {
        uint32_t e = 0;
        *got = seq_lock_sound(&seq.pat, track_sel, (uint32_t)atoi(what + 18) - 1u, &e) >= 0 ? (int)e : -1;
    } else if (!strcmp(what, "snd")) {        /* the selected track's sound playing: a step's engine, -1 its own */
        const step_sound_t *o = snd_of(track_sel);
        *got = o ? (int)o->engine : -1;
    } else if (!strcmp(what, "snd_ready"))   /* the steps' sounds ready */
    {
        *got = 0;
        for (uint32_t i = 0; i < STEP_SOUND_SLOTS; i++) *got += step_sound[i].used;
    } else if (!strcmp(what, "pb_step"))     /* the browser open for a step's sound */
        *got = pb.open && pb.step;
    else if (!strncmp(what, "flt.", 4))      /* the selected synth track's filter's knob N (PRESET_FLT_*) */
        *got = SYNTH_IS_DRUM(track_sel) ? -1 : (int)trk_flt[track_sel][(uint32_t)atoi(what + 4) % PRESET_FLT_N];
    else if (!strncmp(what, "chr.", 4))      /* (0.71) its CHARACTER's and SUB's knob N (PRESET_CHR_*) */
        *got = SYNTH_IS_DRUM(track_sel) ? -1 : (int)trk_chr[track_sel][(uint32_t)atoi(what + 4) % PRESET_CHR_N];
    else if (!strncmp(what, "sc_", 3) && what[3] >= '0' && what[3] <= '5')
        *got = seq.pat.sc[track_sel].knob[what[3] - '0'];
    else if (!strcmp(what, "reduction"))
        *got = grav_reduction[track_sel];
    else if (!strcmp(what, "mix_flt"))       /* the mixer's FILTER on the selected track, its RESONANCE */
        *got = set.mix_flt[track_sel];
    else if (!strncmp(what, "mixlock.", 8) && what[8] >= '0' && what[8] <= '7' && what[9] == '.')
        *got = mix_lock((uint32_t)(what[8] - '0'), (uint32_t)atoi(what + 10) % SEQ_LK_PARAMS);   /* (1.7) the lock
                                              * track T's strip shows of knob P (mixlock.T.P), -1 none */
    else if (!strcmp(what, "mix_res"))
        *got = set.mix_res[track_sel];
    else if (!strcmp(what, "flt_running"))   /* as the render last ran it: 0 open (not run), 1 LP, 2 BP, 3 HP; 0.72
                                              * 4 LADDER, 5 ACID, 6 DIRTY */
        *got = flt_running[track_sel];
    else if (!strcmp(what, "peak"))          /* the selected track's loudest sample in the last block, x 1000 */
        *got = (int)(grav_track_peak[track_sel] * 1000.0f);
    else if (!strcmp(what, "engine_shown"))  /* the sound the pages show: a step's held, its engine */
        *got = (int)engine_shown();
    else if (!strncmp(what, "shown.", 6))    /* the page's knob N (from 0) as shown, -1 none */
        *got = param_value(active_page, (uint32_t)atoi(what + 6));
    else if (!strcmp(what, "pb_sel"))        /* its sound shown, from 0 (a step's: 0 OWN SOUND) */
        *got = pb.open ? pb.sel : -1;
    else if (!strcmp(what, "tab")) {         /* the open page's tab, from 0; tabs: how many */
        uint32_t at;
        tab_count(active_page, &at);
        *got = (int)at;
    } else if (!strcmp(what, "tabs")) {
        uint32_t at;
        *got = (int)tab_count(active_page, &at);
    } else if (!strncmp(what, "led.", 4)) {  /* led.EDIT: 2 lit, 1 half lit, 0 not */
        *got = -1;
        for (uint32_t b = 0; b < NB; b++)
            if (!strcmp(what + 4, BTN_NAME[b]))
                *got = seen.lit_btn >> b & 1u ? 2 : seen.mid_btn >> b & 1u ? 1 : 0;
    }
    else if (!strcmp(what, "preset_grid"))
        *got = ui.preset_shown;
    else if (!strcmp(what, "place"))         /* the name a sound saved takes: places.h's, from 0 */
        *got = ui.place;
    else if (!strcmp(what, "preset_page"))
        *got = ui.preset_page;
    else if (!strncmp(what, "preset_used", 11))
        *got = preset_used(&user_presets, (uint32_t)atoi(what + 11));
    else if (!strcmp(what, "track"))         /* the track selected: 0..3 (S1..S4) */
        *got = track_sel;
    else if (!strncmp(what, "trk_voices", 10))   /* trk_voicesN, trk_engineN: track N's (0..3) */
        *got = set.trk_voices[atoi(what + 10) % SYNTH_S_TRACKS];
    else if (!strncmp(what, "trk_engine", 10))   /* (0..7: D1..D4 are 4..7) */
        *got = *track_engine(atoi(what + 10) % SYNTH_TRACKS);
    else if (!strcmp(what, "seq_playing"))   /* the sequencer: playing, the step playing (-1), steps played */
        *got = seq.playing;
    else if (!strcmp(what, "seq_step"))
        *got = seq.step[track_sel];
    else if (!strcmp(what, "seq_count"))
        *got = (int)seq.count;
    else if (!strcmp(what, "seq_bpm"))       /* the tempo playing (the clock in's when following one) */
        *got = (int)seq_bpm(&seq);
    else if (!strcmp(what, "abl"))            /* (1.6) Link: leads; ON, OVER; a start waits; the last bar's first step */
        *got = seq.lk;                       /* against the session's bar, us (its size); the record not saved yet */
    else if (!strcmp(what, "abl_on"))
        *got = link.r.on;
    else if (!strcmp(what, "abl_over"))
        *got = link.r.net;
    else if (!strcmp(what, "abl_armed"))
        *got = link.armed;
    else if (!strcmp(what, "abl_bar_us"))
        *got = lks.bar_us < 0 ? -lks.bar_us : lks.bar_us;
    else if (!strcmp(what, "abl_clk_us")) {   /* MIDI clock out against the steps, us: its ticks a sixth of a step apart */
        const int32_t tick = seq.lk_step_q8 / 6, d = (seq.due_q8 - seq.clock_q8) % (tick ? tick : 1);
        const int32_t off = d < 0 ? -d : d;
        *got = (int)((float)(off < tick - off ? off : tick - off) * (1.0f / 11.2896f));
    } else if (!strcmp(what, "abl_dirty"))
        *got = link.dirty;
    else if (!strcmp(what, "seq_swing"))
        *got = (int)seq_track_swing(&seq.pat, track_sel);   /* (0.25: the selected track's) */
    else if (!strcmp(what, "seq_length"))
        *got = TRK.length;
    else if (!strcmp(what, "seq_ext"))       /* following MIDI clock in */
        *got = seq.ext;
    else if (!strcmp(what, "seq_page"))      /* the page of steps shown */
        *got = ui.view_page;
    else if (!strcmp(what, "step_mode"))
        *got = ui.step_mode;
    else if (!strcmp(what, "save_sweep"))   /* the white keys SAVE's sweep lights (0: none) */
        *got = (int32_t)save_sweep(plat_ms());
    else if (!strcmp(what, "roll_lo"))
        *got = ui.roll_lo;
    else if (!strcmp(what, "rec"))
        *got = ui.rec;
    else if (!strcmp(what, "rec_live"))      /* recording live; the metronome's clicks begun; its setting */
        *got = ui.rec_live;
    else if (!strcmp(what, "clicks"))
        *got = (int)clicks;
    else if (!strcmp(what, "live_on")) *got = perf.on;
    else if (!strcmp(what, "live_held")) *got = ui.perf_held;
    else if (!strcmp(what, "live_fx")) *got = perf.fx;
    else if (!strcmp(what, "live_cut")) *got = perf.knob[0];
    else if (!strcmp(what, "live_hall")) *got = (int)(perf_value(LV_HALL, fx_params[FX_HALL])+0.5f);
    else if (!strcmp(what, "live_echo")) *got = (int)(perf_value(LV_ECHO, fx_params[FX_ECHO])+0.5f);
    else if (!strcmp(what, "live_drive")) *got = (int)(perf_value(LV_DRIVE, master_color[0])+0.5f);
    else if (!strcmp(what, "live_dj")) *got = (int)perf.add[LV_DJ];
    else if (!strcmp(what, "live_cart")) *got = (int)live_cart(live_pos(), plat_ms());
    else if (!strcmp(what, "mute"))          /* the mixer: the tracks muted (a bit each), the sequencer's too */
        *got = set.mute | seq.mute << 8;
    else if (!strcmp(what, "browser"))       /* the presets' browser: open; its kind (tab), its sounds in all, in the kind; edited */
        *got = pb.open;
    else if (!strcmp(what, "browser_tab"))
        *got = pb.tab;
    else if (!strcmp(what, "browser_shown"))
        *got = pb.shown;
    else if (!strcmp(what, "browser_n"))
        *got = pb.n;
    else if (!strcmp(what, "preset_edited"))
        *got = ui.preset_edited >> track_sel & 1u;
    else if (!strcmp(what, "engine"))        /* the selected track's engine (GRAV_ENGINE_*) */
        *got = *track_engine(track_sel);
    else if (!strcmp(what, "terricons")) {   /* HOME's terricons drawn (a bit each), and those sounding */
        int m = 0;
        for (uint32_t t = 0; t < SEQ_TRACKS; t++)
            m |= track_used(t) << t;
        *got = m;
    } else if (!strcmp(what, "terricons_sounding")) {
        int m = 0;
        for (uint32_t t = 0; t < SEQ_TRACKS; t++)
            m |= (ui.level[t] > 0.02f) << t;
        *got = m;
    } else if (!strcmp(what, "terricons_heard")) {   /* those that sounded since asked last */
        *got = seen.level_heard;
        seen.level_heard = 0;
    } else if (!strcmp(what, "solo"))          /* the tracks soloed */
        *got = ui.solo;
    else if (!strcmp(what, "send"))          /* the selected track's SEND, LEVEL; the effect's RETURN (HALL's AMOUNT) */
        *got = set.send[track_sel];
    else if (!strcmp(what, "level"))
        *got = set.controls[track_sel].level;
    else if (!strcmp(what, "vol"))           /* the selected track's fader */
        *got = set.vol[track_sel];
    else if (!strcmp(what, "pan"))           /* the selected track's PAN, 0 left .. 50 .. 100 right */
        *got = set.pan[track_sel];
    else if (!strcmp(what, "fx_return"))
        *got = fx_params[FX_HALL];
    else if (!strcmp(what, "meter"))         /* the selected track's meter, 0..256 */
        *got = ui.meter[track_sel];
    else if (!strcmp(what, "sky"))           /* GLO's SCREEN: HOME's sky, SKY_* (1 NIGHT, 2 OFF, 3 DAY) */
        *got = set.sky;
    else if (!strcmp(what, "theme"))         /* GLO's SCREEN: the palette chosen + 1 (0: the app's); shown */
        *got = set.theme;
    else if (!strcmp(what, "palette"))
        *got = (int)theme_palette();
    else if (!strcmp(what, "quantize"))      /* (1.15) GLO's QUANTIZE: 1 ON */
        *got = !quant_off();
    else if (!strcmp(what, "metro"))         /* METRO_*: 0 REC, 1 OFF, 2 COUNT */
        *got = set.metro;
    else if (!strcmp(what, "count_in"))      /* the count-in's steps still to come */
        *got = seq.count_in;
    else if (!strcmp(what, "track_swing"))   /* the selected track's own swing (0: the pattern's) */
        *got = TRK.swing;
    else if (!strcmp(what, "seq_skip"))      /* the selected track's step + 1 not played next (0: none) */
        *got = seq.skip[track_sel];
    else if (!strcmp(what, "seq_ahead")) {   /* a note now would go to the next step (late in the one playing) */
        int ahead;
        seq_quantize(&seq, track_sel, &ahead, 0);
        *got = ahead;
    } else if (!strcmp(what, "seq_rounds"))  /* (0.62) the selected track's rounds since PLAY */
        *got = (int)seq.rounds[track_sel];
    else if (!strcmp(what, "seq_hits"))    /* the selected track's notes begun by the sequencer */
        *got = (int)seq.hits[track_sel];
    else if (!strcmp(what, "rec_pos"))
        *got = ui.rec_pos;
    else if (!strncmp(what, "stepnote", 8))  /* stepnoteN, stepnN, stepvelN, steplenN, stepN: step N (0..63); 1.12
                                              * stepnoteN.K: its note K */
        *got = TRK.step[atoi(what + 8) % SEQ_STEPS].note[strchr(what, '.') ? atoi(strchr(what, '.') + 1) & 3 : 0];
    else if (!strncmp(what, "stepn", 5))
        *got = TRK.step[atoi(what + 5) % SEQ_STEPS].n;
    else if (!strncmp(what, "stepvel", 7))
        *got = TRK.step[atoi(what + 7) % SEQ_STEPS].vel;
    else if (!strncmp(what, "steplen", 7))
        *got = TRK.step[atoi(what + 7) % SEQ_STEPS].len;
    else if (!strncmp(what, "step", 4))
        *got = TRK.step[atoi(what + 4) % SEQ_STEPS].on;
    else if (!strcmp(what, "lfo_dest"))
        *got = (int)lfo_destination(*param_of(PAGE_MOD, 2));
    else if (!strcmp(what, "engine_ram"))    /* bytes of the selected track's (first) voice's RAM its engine took */
        *got = (int)grav_plaits_ram_used(synth.track[track_sel].first);
    else if (!strcmp(what, "voices"))        /* GLO VOICES, the selected track's: 0 OFF, 1 MONO, 2..4 POLY; a drum 1 */
        *got = SYNTH_IS_DRUM(track_sel) ? 1 : set.trk_voices[track_sel];
    else if (!strcmp(what, "voices_held"))   /* voices whose note is held */
        *got = (int)synth_voices_held(&synth);
    else if (!strcmp(what, "velocity_off"))  /* GLO VELOCITY off: the keys at a fixed velocity */
        *got = set.velocity_off;
    else if (!strcmp(what, "page"))          /* the page shown (PAGE_*: 4..6 the FX pages) */
        *got = active_page;
    else if (!strcmp(what, "fx_parts"))      /* its parts running: 1 ECHO, 2 HALL */
        *got = grav_fx_parts();
    else if (!strcmp(what, "fx_on"))         /* the effect running (not off) */
        *got = grav_fx_on();
    else if (!strcmp(what, "quality"))       /* TAPE's QUALITY: GRAV_FX_* */
        *got = fx_quality;
    else if (!strcmp(what, "fx_layout"))     /* the settings' effect knobs: FX_LAYOUT */
        *got = set.fx_layout;
    else if (!strncmp(what, "fx", 2))        /* fxN: the effect's knob N (FX_*: 0 HALL .. 7 FEEDBACK) */
        *got = fx_params[atoi(what + 2) % FX_N];
    else if (!strcmp(what, "note"))
        *got = synth.note;
    else if (!strcmp(what, "dirty"))         /* SAVE lit: the settings changed, or the pattern */
        *got = set_dirty || seq.edits != seq.saved;
    else if (!strcmp(what, "vel"))           /* the last key's velocity and pressure */
        *got = seen.vel[ui.last_key];
    else if (!strcmp(what, "prs"))
        *got = ui.prs[ui.last_key];
    else if (!strncmp(what, "turns", 5))    /* turnsN: encoder N's count (plat.h EN_*) */
        *got = seen.turns[atoi(what + 5) % NE];
    else if (!strncmp(what, "osc", 3)) {     /* oscN, modN, envN: parameter N (0..2) of a page, as the knobs left it */
        int i = atoi(what + 3) % 3;
        *got = osc_params[track_sel][i];
    } else if (!strncmp(what, "mod", 3))     /* (0.37: the selected track's) */
        *got = *param_of(PAGE_MOD, (uint32_t)atoi(what + 3) % 3u);
    else if (!strncmp(what, "env", 3)) {     /* (0.58: env3 SUSTAIN, env4 CURVE, ENV 2's; 0.59 env5 RANGE) */
        const uint32_t n = (uint32_t)atoi(what + 3) % PRESET_ENV_N;
        *got = *param_of(n < 3u ? PAGE_ENV : PAGE_ENV_2, n < 3u ? n : n - 3u);
    }
    else
        return 0;
    return 1;
}
#endif
