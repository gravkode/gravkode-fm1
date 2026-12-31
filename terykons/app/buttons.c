/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The buttons: REC, PLAY, OCT-/+, a button pressed and let go (SAVE, SEQ, SEL), DEBUG's knobs.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* (0.77) the active page has a knob that locks (OSC, ENV, the filter's, the mixer's ...) */
static int page_locks(void)
{
    for (uint32_t i = 0; i < 4u; i++) {
        uint32_t page, slot;
        knob_address(i, &page, &slot);
        if (lock_param(page, slot) >= 0)
            return 1;
    }
    return 0;
}

/* REC: stopped, step recording (the keys' notes and chords one step each); playing, live recording; SEQ held, the
 * track cleared */
static void rec_press(void)
{
    if (ui.seq_down) {
        ui.seq_used = 1;
        clear_press(CLR_TRACK);
        return;
    }
    if (active_page == PAGE_SONG) {          /* (1.5) */
        song_rec_press();
        return;
    }
    ui.rec_down = 1;                         /* held recording live, a knob turned locks the step playing */
    ui.rec_used = 0;
    if (ui.rec && seq.playing) {             /* recording live: it stops when let go, unless a knob locked */
        ui.rec_stop = 1;
        return;
    }
    ui.rec = !ui.rec;
    ui.rec_kept = 0;                         /* (a new take: its first note keeps the pattern for UNDO) */
    if (!ui.rec)
        app_say("REC", "OFF");
    else if (seq.playing) {
        if (ui.step_mode || !page_locks())   /* (0.77) on a page whose knobs lock, there: hold REC and
                                                         * turn them (until 0.76 HOME, the page to open again) */
            show_home();
        app_say("REC", "LIVE");
    } else {
        show_home();
        ui.rec_pos = (uint8_t)(ui.view_page * SEQ_PAGE < TRK.length ? ui.view_page * SEQ_PAGE : 0u);
        rec_step_say();
    }
}

/* PLAY: the sequencer started (REC on: recording live from the start; METRONOME COUNT: after a bar), or stopped */
static void play_press(void)
{
    if (seq.playing) {
        seq.want = SEQ_WANT_STOP;
        app_say("STOP", "");
    } else if (link_play_press()) {          /* (1.6: it waited for Link's bar) */
        ;
    } else {
        const int count = ui.rec && set.metro == METRO_COUNT && !seq.ext && !seq.lk;
        seq.count_in = count ? 16u : 0u;
        if (song_go())
            return;
        app_say(ui.rec ? "REC" : "PLAY", ui.rec ? (count ? "COUNT IN" : "LIVE") : seq.ext ? "MIDI CLOCK" : "");
        seq_play();
    }
}

/* OCT- and OCT+: SAVE held, the preset slots' page; SONG, its rows; step mode, a step held: it copied (OCT-), pasted on
 * the steps held (OCT+), 0.77; (1.9) a page with others beside it: the one before or after, as its button tapped again
 * goes on (not in step mode, the keys the steps there; the mixer's mute in it too). Else, and with EDIT held on every
 * page: step mode, the steps' page; the octave */
static void octave_press(int32_t e)
{
    if (ui.preset_down) {
        ui.preset_page = (uint8_t)clamp((int32_t)ui.preset_page + e, 0, 3);
        ui.preset_used = ui.preset_shown = ui.redraw = 1;
    } else if (active_page == PAGE_LIVE || live_calls()) {   /* (1.14) */
        live_call();
        perf_oct(e);
    } else if (active_page == PAGE_SONG) {   /* (1.5) */
        song_row_press(e > 0);
    } else if (ui.step_mode && (ui.lock_held || ui.step_held >= 0)) {
        if (e < 0)
            step_copy();
        else
            step_paste();
    } else if (!ui.edit_down && !ui.sel_down && (!ui.step_mode || IS_MIXER_PAGE(active_page)) && pages_turn(e)) {
        ui.page_moved = 1;                   /* (GLO, FX or ARP held: no next page when let go) */
    } else if (ui.step_mode) {
        char t[4];
        ui.view_page = (uint8_t)clamp((int32_t)ui.view_page + e, 0, SEQ_PAGES - 1);
        ui.lock_held = 0;
        ui.step_held = -1;                   /* (0.63: the grid's step held too. Its key let go is not seen after
                                              * this, so it stayed held with no key down: K1..K3 its note, velocity
                                              * and length, ALGO its COND, EDIT + K4 its SLIDE, PRESET its sound, until
                                              * another step was tapped) */
        lock_hear();
        int_text(ui.view_page + 1, t);
        app_say("PAGE", t);
    } else
        octave_step(e);
}

/* a button pressed. The presets' browser open: OCT-/OCT+ its tabs, by kind (1.14); another button closes it, keeping
 * the sound, and acts. HOME, SEQ, SEL and SAVE act when let go (held, they change the keys
 * and the knobs) */
static void button_press(uint32_t k)
{
    ui.clear_until = clr.down = 0;           /* (1.13: CLEAR's screen over, and REC's hold for the sound) */
    if (k != B_HOME) ui.home_used |= ui.home_down;   /* (1.7) another button while HOME, SEQ or EDIT is held: they are no */
    if (k != B_SEQ) ui.seq_used |= ui.seq_down;      /* taps when let go (HOME + FX opened FX, then went to HOME; SEQ + */
    if (k != B_EDIT) ui.edit_used |= ui.edit_down;   /* PLAY played, then turned step mode on) */
    const uint32_t down = plat_buttons();            /* (1.16: SEL, GLO and ARP too, if still down: two taps in one long frame */
    if (k != B_SEL && (down & 1u << B_SEL)) ui.sel_used |= ui.sel_down;   /* are two taps; FX held is LIVE's: live_calls) */
    if (ui.page_down && k + 1u != ui.page_down && (down & 1u << (ui.page_down - 1u)) && !live_calls()) ui.page_moved = 1;
    if (ui.home_down ? k == B_SEL || k == B_FX : k == B_HOME && (ui.sel_down || live_calls())) {   /* HOME and SEL, (1.14)
                                              * HOME and FX: LIVE for good; from it, HOME */
        ui.home_used = ui.page_moved = 1;
        ui.sel_down = ui.home_shown = 0;
        ui.patterns_until = ui.tracks_until = ui.splash_until = 0;
        pb_close();
        active_page = active_page == PAGE_LIVE && !ui.perf_held ? PAGE_HOME : PAGE_LIVE;
        ui.perf_held = 0;
        page_said();
        return;
    }
    if (ui.home_down && (k == B_OCTDN || k == B_OCTUP || k == B_REC || k == B_SEQ || k == B_EDIT)) {   /* HOME held:
                                                                         * the pattern's COPY, PASTE, CLEAR (no page
                                                                         * change after); 0.49: PASTE asked first (CLEAR
                                                                         * too until 1.12), SEQ UNDO; 0.77: EDIT RELOAD,
                                                                         * asked */
        const int asked = ui.confirm == k;
        ui.home_used = 1;
        ui.confirm = 0;
        if (k == B_OCTDN)
            pattern_copy();
        else if (k == B_SEQ) {
            if (!song_undo())                /* (1.5: on SONG, the song's) */
                pattern_undo();
        }
        else if (k == B_OCTUP)
            pattern_paste(!asked);
        else if (k == B_EDIT)
            pattern_reload(!asked);
        else
            clear_press(CLR_PATTERN);
        ui.redraw = 1;
        return;
    }
    if (ui.seq_down && !pb.open && (k == B_OCTDN || k == B_OCTUP)) {   /* (0.77) SEQ held: the track's COPY, PASTE
                                             * (asked); not in the presets' browser SEQ and PRESET opened, whose
                                             * OCT-/+ turn its kinds of sound */
        const int asked = ui.confirm == CONFIRM_TRACK;
        ui.seq_used = 1;
        ui.confirm = 0;
        if (k == B_OCTDN)
            track_copy();
        else
            track_paste(!asked);
        ui.redraw = 1;
        return;
    }
    if (pb.open && !(k == B_EDIT && !pb.step)) {
        if (k == B_OCTUP || k == B_OCTDN) {  /* (1.14; until then OCT+ the engine's alone, OCT- the sound back) */
            pb_kind(k == B_OCTUP ? 1 : -1);
            return;
        }
        pb_close();
    }
    switch (k) {
    case B_HOME:
        ui.home_down = 1;
        ui.home_used = ui.home_shown = 0;
        chain.bn = 0;
        ui.home_at = plat_ms();
        break;
    case B_GLO:                              /* from another page its page at once; on its own pages the next
                                              * when let go, unless SELECT jumped meanwhile (as EDIT) */
    case B_ARP:
        ui.perf_held = 0;
        ui.page_down = (uint8_t)(k + 1u);
        ui.page_moved = page_button(active_page) != k;
        if (ui.page_moved)
            page_open(k);
        break;
    case B_FX:                               /* (1.14) held: LIVE, over the page shown (live_follow); a tap: its own page,
                                              * when let go (until 1.13 as it went down) */
        ui.page_down = B_FX + 1u;
        ui.page_moved = 0;
        ui.fx_at = plat_ms();
        break;
    case B_LFO:
    case B_ENV:
        page_open(k);
        break;
    case B_PLAY:
        play_press();
        break;
    case B_REC:
        rec_press();
        break;
    case B_SEQ:                              /* (let go: step mode on or off; held, a white key the length) */
        ui.seq_down = 1;
        ui.seq_used = ui.len_kept = 0;
        ui.confirm = 0;
        ui.seq_at = plat_ms();
        break;
    case B_EDIT:                             /* let go, tapped: the sound's next page. Held, a white key clears a step's
                                              * locks, SELECT jumps the sound's pages */
        ui.edit_down = 1;
        ui.edit_used = 0;
        ui.edit_at = plat_ms();
        if (ui.seq_down) {                   /* (0.62) SEQ held: the track's locks on every step cleared */
            ui.seq_used = ui.edit_used = 1;
            lock_clear_all();
        }
        break;
    case B_SEL:                              /* (let go: the mixer, from every page, 0.26.2) */
        ui.sel_down = 1;
        ui.sel_fill = ui.sel_used = 0;
        ui.sel_at = plat_ms();
        break;
    case B_OCTDN:
    case B_OCTUP:
        octave_press(k == B_OCTUP ? 1 : -1);
        break;
    case B_SAVE:                             /* (latched before the keys: a tap saves when let go) */
        break;
    default:
        app_say("BUTTON", BTN_NAME[k]);
        break;
    }
}

/* SAVE's settings, then the pattern. (1.3) Each frame until done: not while a pattern's own sounds go into the flash (its
 * save: a few frames; settings_rec needs their room) */
static void settings_save(void)
{
    if (!ui.set_req || pown_saving())
        return;
    ui.set_req = 0;
    const settings_t *const s = settings_rec();
    const uint32_t sum = set_sum_of(s);
    if ((!set_stored_any || sum != set_stored_sum) && plat_store_save(OBJ_SETTINGS, s, sizeof *s) != 0) {
        app_say("SAVE", "FAILED");
        return;
    }
    set_stored_sum = sum;
    set_stored_any = 1;
    set_dirty = 0;
    song_keep();                             /* (1.5) */
    link_keep(1);                            /* (1.6) */
    ui.save_req = 1;
    ui.sweep_at = plat_ms() | 1u;            /* the white keys light first to last */
}

/* SAVE let go: a tap saves the settings (and the presets waiting), and so does a hold that only showed the preset
 * slots; held to save a sound, its slot saved it (a page or a name chosen and no slot: PRESET NOT SAVED) */
static void save_let_go(void)
{
    ui.preset_down = 0;
    ui.redraw = 1;
    if (ui.preset_used && !ui.preset_saved)
        app_say("PRESET", "NOT SAVED");
    else if (!ui.preset_used && files_restart)   /* (the computer's settings kept) */
        app_say("SETTINGS IN", "RESTARTING");
    else if (!ui.preset_used) {
        ui.set_req = 1;
        settings_save();
        if (preset_dirty) preset_write_req = 1;
    }
    ui.preset_shown = 0;
}

/* (0.77) stopped, nothing touched for AUTOSAVE_MS and nothing heard for QUIET_MS: the settings saved, if they changed
 * and have stayed as they are for a check (not while a computer's stream of controllers changes them): every track's
 * sound, the mixer, the tempo, the pattern and the chain. Not with a button, a key or a knob in use, the presets'
 * browser open, the computer's settings in (a restart soon), or the flash busy with a pattern. (Since 1.1.1 a save goes
 * between USB audio's packets: app.h FM1B_ERASE_SLICED) */
#define AUTOSAVE_MS 2000u
#define QUIET_MS 3000u
static void settings_autosave(uint32_t now)
{
    static uint32_t at, sum_seen;
    /* Keep the saved settings stable across a companion backup or restore. */
    if ((files_at && now - files_at < FILES_QUIET_MS) ||
        seq.playing || seq_starting() || ui.btn || ui.keys || pb.open || files_restart || bank_busy(&bank) || ui.copy_req ||
        now - ui.idle_at < AUTOSAVE_MS || now - ui.quiet_at < QUIET_MS) {
        at = 0;
        return;
    }
    if (at && (int32_t)(now - at) < 500)     /* (1.6.1: signed: after a failed one `at` lies ahead) */
        return;
    const int first = !at;
    static uint32_t song_seen;
    at = now | 1u;
    if (song_dirty() && song_seen == song.edits && !first)   /* (1.5) the song, as the settings */
        song_keep();
    song_seen = song.edits;
    if (!first)                              /* (1.6) and Link's */
        link_keep(0);
    const settings_t *const s = settings_rec();
    const uint32_t sum = set_sum_of(s);
    if (set_stored_any && sum == set_stored_sum) {
        set_dirty = 0;                       /* (turned and back: nothing to save) */
        return;
    }
    if (first || sum != sum_seen) {          /* (changed since the last check: once more, a moment later) */
        sum_seen = sum;
        return;
    }
    if (plat_store_save(OBJ_SETTINGS, s, sizeof *s) != 0) {
        app_say("SAVE", "FAILED");
        at = now + 60000u;                   /* (a minute before trying again) */
        return;
    }
    set_stored_sum = sum;
    set_stored_any = 1;
    set_dirty = 0;
    FOR_TESTS(seen.autosaves++;)
    ui.redraw = 1;
}

/* SEQ let go, unless it set the length: step mode (every track, the white keys the steps), or back where it was */
static void seq_let_go(void)
{
    ui.seq_down = 0;
    if (ui.confirm == CONFIRM_TRACK)         /* (0.77: a track's PASTE asked, SEQ let go: not done) */
        ui.confirm = 0;
    if (ui.seq_used) {
        lock_hear();                         /* (0.62: the pattern's locks no longer heard alone) */
        return;
    }
    if (ui.rec) {                            /* recording: SEQ never ends it (until 0.47 a tap did, into step
                                              * mode); held while playing, it erases */
        app_say(seq.playing ? "HOLD SEQ" : "REC ON", seq.playing ? "TO ERASE" : "REC TO STOP");
        return;
    }
    if (ui.step_mode && active_page != PAGE_HOME) {   /* step mode on another page: its grid again (as a
                                              * page's button from another page), the page left to go back to */
        ui.step_held = -1;
        ui.seq_from = active_page;
        ui.seq_from_home = home_page;
        active_page = home_page = PAGE_HOME;
        ui.roll_lo = 0xFF;
        page_said();
        ui.redraw = 1;
        return;
    }
    ui.step_mode = ui.step_mode == 0 ? 1u : ui.step_mode == 1 ? 2u : 0u;   /* (0.31: every track, the track alone,
                                                                         * back) */
    ui.step_held = -1;
    if (!ui.step_mode) {
        ui.lock_held = 0;
        lock_hear();
    }
    if (ui.step_mode == 1) {
        ui.rec = 0;
        ui.seq_from = active_page;
        ui.seq_from_home = home_page;
        active_page = home_page = PAGE_HOME;
    } else if (ui.step_mode == 2)
        ui.roll_lo = 0xFF;
    else if (IS_SOUND_PAGE(ui.seq_from))     /* (the track's own sound page: it may be another track now) */
        sound_activate(ui.sound_page[track_sel]);
    else {
        active_page = ui.seq_from;
        home_page = ui.seq_from_home;
    }
    if (ui.step_mode == 2)
        app_say(TRACK_NAME[track_sel], SYNTH_IS_DRUM(track_sel) ? "STEPS" : "NOTES");
    else
        app_say("STEP", ui.step_mode ? "ON" : "OFF");
    ui.redraw = 1;
}

/* (1.2) SEL held while the song plays: a fill, from FILL_MS on until it is let go. The steps whose COND is FILL play,
 * those with NOT FILL don't. A tap is the mixer's, as ever, and no fill */
#define FILL_MS 200u
static void fill_follow(void)
{
    const uint8_t on = ui.sel_down && seq.playing && (ui.sel_fill || plat_ms() - ui.sel_at >= FILL_MS);
    if (on)
        ui.sel_fill = 1;
    if (on != seq.fill) {
        seq.fill = on;
        app_say("FILL", on ? "ON" : "OFF");
    } else if (on && !memcmp(ui.msg[0], "FILL", 5))
        ui.msg_until = plat_ms() + 300u;     /* (said as long as it lasts) */
}

/* SEL let go: the mixer, again its pages one after another (PAN, FILTER, the sidechain's two), then back to the page it was
 * opened on */
static void sel_follow(uint32_t btn)
{
    if (ui.sel_down && !(btn & 1u << B_SEL)) {
        ui.sel_down = 0;
        if (ui.sel_fill || ui.sel_used)
            ;                                /* (it was a fill, or another button's) */
        else if (active_page == PAGE_MIXER)
            active_page = PAGE_PAN;
        else if (active_page == PAGE_PAN)
            active_page = PAGE_MIX_FLT;
        else if (active_page == PAGE_MIX_FLT)
            active_page = PAGE_SC;
        else if (active_page == PAGE_SC)
            active_page = PAGE_SC_TIME;
        else if (active_page == PAGE_SC_TIME) {
            if (IS_SOUND_PAGE(ui.mixer_from))   /* the track's own sound page: it may be another track now */
                sound_activate(ui.sound_page[track_sel]);
            else
                active_page = ui.mixer_from;
        } else {
            ui.mixer_from = ui.perf_held && active_page == PAGE_LIVE ? ui.perf_from : active_page;
            active_page = PAGE_MIXER;
        }
        if (!ui.sel_fill && !ui.sel_used)
            page_said();
        ui.redraw = 1;
    }
}

/* EDIT tapped: the selected track's sound, the page shown last (OSC at first); on one of its pages the next,
 * round */
static void sound_next(void)
{
    sound_activate(IS_SOUND_PAGE(active_page) ? ui.sound_page[track_sel] + 1u : ui.sound_page[track_sel]);
    page_said();
}

/* the buttons let go: SAVE, HOME (its page, unless it picked a pattern), SEQ, EDIT, SEL */
static void buttons_let_go(uint32_t btn)
{
    if (ui.preset_down && !(btn & 1u << B_SAVE))
        save_let_go();
    if (ui.home_down && !(btn & 1u << B_HOME)) {
        ui.home_down = 0;
        ui.confirm = 0;                      /* (0.49: CLEAR or PASTE asked, HOME let go: not done) */
        if (chain.bn >= 2u)                  /* two or more patterns picked: the chain */
            chain_start();
        chain.bn = 0;
        if (ui.home_shown)
            ui.redraw = 1;
        ui.home_shown = 0;
        if (!ui.home_used)
            page_open(B_HOME);
    }
    if (ui.seq_down && !(btn & 1u << B_SEQ))
        seq_let_go();
    if (ui.edit_down && !(btn & 1u << B_EDIT)) {   /* (0.35; 0.46: a tap the sound's pages, a hold LOCK mode,
                                                    * until 0.52; 0.53: held, a word on where the locks went) */
        ui.edit_down = 0;
        if (ui.edit_used)
            ;
        else if (plat_ms() - ui.edit_at >= HINT_MS)
            ;                                /* (0.54: held, its hint shown: let go, nothing; 0.53 LOCKS: SEQ, HOLD A
                                              * STEP said here, LOCK mode on or off until 0.52) */
        else {
            pb_close();
            sound_next();
        }
    }
    if (ui.rec_down && !(btn & 1u << B_REC)) {   /* REC let go: pressed recording live, untouched, it stops */
        ui.rec_down = 0;
        if (ui.rec_stop && !ui.rec_used && ui.rec) {
            ui.rec = 0;
            app_say("REC", "OFF");
        }
        ui.rec_stop = 0;
    }
    if (ui.page_down && !(btn & 1u << (ui.page_down - 1u))) {   /* GLO, FX, ARP tapped on their own pages */
        const uint32_t k = ui.page_down - 1u;
        ui.page_down = 0;
        if (!ui.page_moved && (k == B_FX || page_button(active_page) == k))
            page_open(k);
        if (k == B_FX && ui.perf_held)
            live_leave();
    }
    sel_follow(btn);
}

/* the CPU at 396 MHz from the next start, as the saved settings say (DEBUG's K3); the platform asks once, before
 * its set-up, and starts at 360 after a start that failed (plat.h APP_CPU_396). A record from before 0.44 is shorter:
 * 360 */
int app_cpu_396(void)
{
    settings_t s;
    const uint32_t n = __builtin_offsetof(settings_t, cpu) + 1u;
    return plat_store_head(OBJ_SETTINGS, &s, n) == (int)n && s.cpu == 1u;
}

/* DEBUG's knobs: K1 one core or two, K2 its counts reset, K3 the next start's MHz */
static void debug_turn(uint32_t index, int32_t e)
{
    if (index == 0u) {
        grav_dual_core = e > 0;
        app_say("CORES", grav_dual_core ? "2" : "1");
    } else if (index == 1u) {
        grav_debug_reset = 1;
        plat_audio_debug_reset();
        ui.debug_xruns_base = plat_xruns();
        ui.turn_max = ui.turn_ms = 0;
        app_say("DEBUG", "RESET");
    } else if (index == 2u) {                /* the CPU's clock from the next start (SAVE keeps it, as GLO's) */
        const uint8_t v = e > 0;
        if (v != set.cpu) {
            set.cpu = v;
            set_dirty = 1;
        }
        app_say("CPU", set.cpu == (uint8_t)plat_cpu_396() ? (set.cpu ? "396 MHZ" : "360 MHZ") :
                       set.cpu ? "396 MHZ: SAVE, RESTART" : "360 MHZ: SAVE, RESTART");
    }
}
