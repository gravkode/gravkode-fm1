/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* A page's button, following the record and the sequencer, the settings saved when quiet, the
 * lights, a page opened; the keys: tap tempo, a key down and up (a note, a step, a pattern, the length).
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static uint32_t page_button(uint32_t page)   /* the button that opens a page */
{
    return IS_HOME_PAGE(page) ? B_HOME : IS_SOUND_PAGE(page) ? B_EDIT : page == PAGE_MOD ? B_LFO :
           IS_ENV_PAGE(page) ? B_ENV :
           page == PAGE_GLO || page == PAGE_MIDI || page == PAGE_USB || page == PAGE_SCREEN || page == PAGE_DEMOS ||
           page == PAGE_DEBUG || page == PAGE_BLE || page == PAGE_BT_AUDIO || page == PAGE_LINK ? B_GLO :
           IS_MIXER_PAGE(page) ? B_SEL :
           IS_ARP_PAGE(page) ? B_ARP : B_FX;
}

/* recording live follows the sequencer: once it stops (PLAY, a MIDI stop), no more; the metronome and MIDI in's
 * notes while it lasts; SEQ held, the selected track's steps erased as they come */
#define ERASE_MS 300u                        /* (SEQ held this long; until 0.54, 150 ms: a slow tap erased a step) */
static void rec_follow(uint32_t now)
{
    if (ui.rec && seq.playing)
        ui.rec_live = 1;
    else if (ui.rec && ui.rec_live) {
        ui.rec = 0;
        ui.redraw = 1;
    }
    if (!ui.rec)
        ui.rec_live = 0;
    seq.beats = (uint8_t)(ui.rec && seq.playing && set.metro != METRO_OFF);
    const uint8_t ending = rec_midi_on && !(ui.rec && seq.playing);
    rec_midi_on = (uint8_t)(ui.rec && seq.playing);
    if (ending)
        for (uint32_t i = 0; i < LIVE_SLOTS; i++)
            live_release(i, now);
    if (ui.rec && seq.playing && ui.seq_down && (!ui.seq_used || ui.erasing) && now - ui.seq_at >= ERASE_MS) {
        static uint8_t of, in;
        static uint32_t round;
        const int started = !ui.erasing;
        const uint32_t f = plat_lock();      /* (the sequencer's step, round and pattern, as one) */
        const uint32_t st = (uint32_t)seq.step[track_sel], len = TRK.length, rounds = seq.rounds[track_sel];
        /* (1.16) every step since the last look, not the one playing alone: a look may take longer than a step (a frame of
         * a heavy pattern), and the steps between two of them stayed. Another pattern in since, or this one begun again (a
         * MIDI start: back with no round over): from its first step, and none that has not been heard */
        uint32_t i = (uint32_t)ui.lane_step;
        if (started || of != track_sel)
            i = st;
        else if (in != seq.pattern || rounds - round != (st < i) || i >= SEQ_STEPS)
            i = 0;
        of = track_sel;
        in = seq.pattern;
        round = rounds;
        if (st < len)
            for (;; i = i + 1u < len ? i + 1u : 0u) {
                if (TRK.step[i].on || seq_lock_mask(&seq.pat, track_sel, i, 0)) {
                    if (ui.erasing != 2 || undo_of != (int8_t)seq.pattern)   /* (an erase: HOME + SEQ puts back what it took) */
                        undo_keep();
                    ui.erasing = 2;
                    TRK.step[i].on = 0;
                    seq_lock_clear(&seq.pat, track_sel, (int32_t)i);   /* (0.35: its locks too) */
                    seq.edits++;
                }
                if (i == st)
                    break;
            }
        plat_unlock(f);
        if (started) {
            if (!ui.erasing) ui.erasing = 1;
            ui.seq_used = 1;                 /* (SEQ let go: no step mode) */
            app_say("ERASE", TRACK_NAME[track_sel]);
        }
    } else if (ui.erasing) {
        ui.erasing = 0;
        ui.redraw = 1;
    }
}

/* what the sequencer played since: each track's note begun (its lights and terricon flash), the selected track's step,
 * the quarter notes (the bar's first marked) */
static void seq_follow(uint32_t now)
{
    for (uint32_t t = 0; t < SEQ_TRACKS; t++)
        if (seq.hits[t] != ui.shown_hits[t]) {
            ui.shown_hits[t] = seq.hits[t];
            ui.hit_at[t] = now;
        }
    if (seq.step[track_sel] != ui.lane_step) {
        ui.lane_step = seq.step[track_sel];
        ui.step_at = now;
    }
    if (seq.playing) {
        const uint32_t count = seq.count;
        if (count != ui.beat_count) {
            ui.beat_count = count;
            if (count && (count - 1u) % 4u == 0u) {
                ui.beat_at = now;
                ui.beat_bar = (count - 1u) % 16u == 0u;
            }
        }
    }
}

/* the keys' lights (lit, mid, dim; a mode's own, else as the keys are held) */
typedef struct { uint32_t lit, mid, dim; } key_lights_t;

#define SWEEP_MS 35u                         /* SAVE's sweep: a white key every 35 ms, then all 250 ms more */
#define SWEEP_HOLD 250u

static uint32_t save_sweep(uint32_t now)     /* the white keys SAVE's sweep lights now, first to last (0: none) */
{
    const uint32_t since = now - ui.sweep_at, n = since / SWEEP_MS + 1u;
    if (!ui.sweep_at || since >= SWEEP_MS * 16u + SWEEP_HOLD)
        return 0;
    return n < 16u ? n : 16u;
}

static void lock_lights(key_lights_t *l, uint32_t now)   /* LOCK: a step held or locked lit, one on mid, the
                                                           * rest dim; black 1..8 the tracks, the selected lit */
{
    for (uint32_t i = 0; i < SEQ_PAGE; i++) {
        const uint32_t s = ui.view_page * SEQ_PAGE + i, bit = 1u << WHITE_KEYS[i];
        if ((ui.lock_held >> i & 1u) || seq_lock_mask(&seq.pat, track_sel, s, 0))
            l->lit |= bit;
        else if (TRK.step[s].on && s < TRK.length)
            l->mid |= bit;
        else
            l->dim |= bit;
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        const uint32_t bit = 1u << BLACK_KEYS[t];
        if (t == track_sel || now - ui.hit_at[t] < 80u)
            l->lit |= bit;
        else
            l->mid |= bit;
    }
}

static void step_lights(key_lights_t *l, uint32_t now)   /* step mode: a step on lit, off within the length mid,
                                                           * past it dim; the one playing the other way round; the
                                                           * held one lit. Black 1..8 the tracks: the selected lit,
                                                           * a note flashing, one with no voice dim */
{
    const uint32_t length = TRK.length;
    for (uint32_t i = 0; i < SEQ_PAGE; i++) {
        const uint32_t s = ui.view_page * SEQ_PAGE + i, bit = 1u << WHITE_KEYS[i];
        const int on = TRK.step[s].on, inside = s < length;
        const int playing = seq.playing && seq.step[track_sel] == (int32_t)s;
        if (ui.step_held == (int8_t)s || (playing ? !on : on && inside))
            l->lit |= bit;
        else if (inside && !playing)
            l->mid |= bit;
        else if (!inside)
            l->dim |= bit;
    }
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        const uint32_t bit = 1u << BLACK_KEYS[t];
        if (t == track_sel || now - ui.hit_at[t] < 80u)
            l->lit |= bit;
        else if (SYNTH_IS_DRUM(t) || set.trk_voices[t])
            l->mid |= bit;
        else
            l->dim |= bit;
    }
}

static void mixer_lights(key_lights_t *l, uint32_t now)   /* the mixer: white 1..8 a track playing lit,
                                                            * muted dim; black 1..8 soloed lit, a note flashing */
{
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {
        const uint32_t w = 1u << WHITE_KEYS[t], b = 1u << BLACK_KEYS[t];
        if (set.mute >> t & 1u)
            l->dim |= w;
        else
            l->lit |= w;
        if (ui.solo >> t & 1u)
            l->lit |= b;
        else if (now - ui.hit_at[t] < 80u)
            l->mid |= b;
        else
            l->dim |= b;
    }
}

static void pattern_lights(key_lights_t *l, uint32_t now)   /* HOME held: the playing pattern lit, the next
                                                              * blinking, one with steps mid, an empty one dim */
{
    const uint32_t used = patterns_used();
    for (uint32_t n = 0; n < BANK_PATTERNS; n++) {
        const uint32_t bit = 1u << WHITE_KEYS[n];
        if (n == seq.pattern || (n == seq.next && (now / 125u) & 1u))
            l->lit |= bit;
        else if (used & 1u << n || n == seq.next)
            l->mid |= bit;
        else
            l->dim |= bit;
    }
}

static void song_lights(key_lights_t *l, uint32_t now)   /* (1.5) SONG: the row's pattern lit, as HOME held; black 1..8 its
                                                           * tracks, one muted dim. Recording: the pattern playing's */
{
    const int row = song.rec != 2u && song.at < song.s.n;
    const uint32_t mute = row ? song.s.row[song.at].mute : song.rec == 2u ? seq.mute : 0xFFu;
    pattern_lights(l, now);
    for (uint32_t i = 0; song.rec != 2u && i < BANK_PATTERNS; i++)
        if (l->lit >> WHITE_KEYS[i] & 1u)
            l->lit ^= 1u << WHITE_KEYS[i], l->mid |= 1u << WHITE_KEYS[i];
    if (row)
        l->lit |= 1u << WHITE_KEYS[song.s.row[song.at].pattern];
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        *(mute >> t & 1u ? &l->dim : &l->lit) |= 1u << BLACK_KEYS[t];
}

static void slot_lights(key_lights_t *l)   /* SAVE held: the page's preset slots, a saved one mid, the key just
                                            * pressed lit */
{
    for (uint32_t n = 0; n < 16u; n++) {
        const uint32_t bit = 1u << WHITE_KEYS[n], slot = 16u * ui.preset_page + n;
        if (ui.key_preset & bit) l->lit |= bit;
        else if (preset_used(&user_presets, slot)) l->mid |= bit;
        else l->dim |= bit;
    }
}

/* the lights: the buttons (the open page's blinking, PLAY green on the beat, red recording; SAVE with something
 * unsaved, SEQ in step mode, FX with the effect on) and the keys */
static void lights(uint32_t btn, uint32_t keys)
{
    const uint32_t now = plat_ms(), play = 1u << B_PLAY;
    rec_follow(now);
    seq_follow(now);
    uint32_t lit = (btn & ~play) | (set_dirty || preset_dirty || seq.edits != seq.saved || song_dirty() ||
                          link.dirty ? 1u << B_SAVE : 0u) |
                   (ui.step_mode ? 1u << B_SEQ : 0u), mid = 0;
    if (grav_fx_on())                        /* (0.50: half lit, the open page's button lit; full until 0.49) */
        mid |= 1u << B_FX;
    if (seq_arp_on(&seq, track_sel))         /* the selected track's arp on */
        mid |= 1u << B_ARP;
    lit |= 1u << page_button(active_page);   /* the open page's button, steady: which page of its, the tabs
                                              * say (its blink's speed until 0.49) */
    if (ui.step_mode && active_page != PAGE_HOME) {   /* step mode past its grid, the keys the steps: SEQ
                                              * blinking (0.35..0.52: LOCK mode's EDIT) */
        lit &= ~(1u << B_SEQ);
        if (now % 500u < 250u)
            lit |= 1u << B_SEQ;
        else
            mid |= 1u << B_SEQ;
    }
    if (ui.rec || song.rec) {                /* PLAY red; REC lit on each beat recording live, else blinking */
        const int on = seq.playing ? now - ui.beat_at < (ui.beat_bar ? 120u : 60u) : (now / 125u) & 1u;
        lit |= play;
        if (on)
            lit |= 1u << B_REC;
        else
            mid |= 1u << B_REC;
    } else if (seq.playing && now - ui.beat_at < (ui.beat_bar ? 120u : 60u))
        lit |= LED_PLAY_GREEN;               /* PLAY green on each beat, longer on the bar's first */
    key_lights_t k = {keys, 0, 0};
    if (ui.preset_down || ui.home_down || ui.step_mode || IS_MIXER_PAGE(active_page) || active_page == PAGE_LIVE ||
        active_page == PAGE_SONG) {
        k.lit = k.mid = 0;
        if (ui.preset_down)
            slot_lights(&k);
        else if (ui.home_down)
            pattern_lights(&k, now);
        else if (active_page == PAGE_LIVE) {  /* (the mixer's; white 9..16 the effects) */
            mixer_lights(&k, now);
            for (uint32_t i = 8; i < 16u; i++)
                *(perf.held >> (i - 8u) & 1u ? &k.lit : &k.mid) |= 1u << WHITE_KEYS[i];
        }
        else if (active_page == PAGE_SONG)
            song_lights(&k, now);
        else if (IS_MIXER_PAGE(active_page))   /* (0.53: in step mode too) */
            mixer_lights(&k, now);
        else if (active_page == PAGE_HOME)
            step_lights(&k, now);
        else                                 /* (0.53: step mode past its grid; LOCK mode's until 0.52) */
            lock_lights(&k, now);
    } else if (scale_keys() && active_page != PAGE_TEMPO)   /* (1.12) SCALE on: its ROOT's keys half lit */
        for (uint32_t i = 0; i < 16u; i += bits_of(SCALE_MASK[scale_type()]))
            k.mid |= 1u << WHITE_KEYS[i] & ~keys;
    {
        const uint32_t n = save_sweep(now);
        for (uint32_t i = 0; n && i < 16u; i++) {   /* SAVE tapped: lit first to last, then all a moment */
            const uint32_t bit = 1u << WHITE_KEYS[i];
            k.lit &= ~bit;
            k.mid &= ~bit;
            k.dim &= ~bit;
            if (i < n)
                k.lit |= bit;
            else
                k.dim |= bit;
        }
        if (!n)
            ui.sweep_at = 0;
    }
    uint32_t dim = ((1u << NB) - 1u) & ~lit & ~mid;
    if (!(lit & LED_PLAY_GREEN) && !(lit & play))
        dim = (dim & ~play) | LED_PLAY_GREEN;   /* PLAY glows green, as the other buttons glow */
    else
        dim &= ~play;
    plat_lights(lit, k.lit, dim, k.dim, 2);
    plat_lights_mid(mid, k.mid);
    FOR_TESTS(seen.lit_btn = lit; seen.mid_btn = mid;)   /* (0.50: expect led.EDIT) */
}

static void page_open(uint32_t k)            /* a page's button: its page (HOME, GLO, FX again: the next one) */
{
    if (k == B_FX)                           /* FX again: the next of its pages, and round */
        for (uint32_t i = 0; i < sizeof TABS_FX; i++)
            if (TABS_FX[i] == active_page) {
                fx_page = TABS_FX[(i + 1u) % sizeof TABS_FX];
                break;
            }
    if (k == B_HOME && ui.step_mode) {       /* from step mode (every track): HOME's own view, the one track */
        show_home();
        app_say("HOME", TRACK_NAME[track_sel]);
        return;
    }
    if (k == B_HOME) {                       /* HOME is home: from every page the terricons; on them TEMPO, on
                                              * TEMPO PATTERN (1.3), on that SONG (1.5), then the terricons again. (0.36.2..0.45: the
                                              * sound's pages too, round: EDIT's now) */
        active_page = home_page = active_page == PAGE_HOME ? PAGE_TEMPO : active_page == PAGE_TEMPO ? PAGE_PATTERN :
                                  active_page == PAGE_PATTERN ? PAGE_SONG : PAGE_HOME;
        page_said();
        ui.redraw = 1;
        return;
    }
    if (k == B_GLO)                          /* GLO: GLO; again its next page (MIDI, USB, BT, BT AUDIO, LINK, SCREEN, DEMOS, DEBUG:
                                              * its tabs' order), and round */
        for (uint32_t i = 0; i < sizeof TABS_GLO; i++)
            if (TABS_GLO[i] == active_page) {
                glo_page = TABS_GLO[(i + 1u) % sizeof TABS_GLO];
                break;
            }
    if (k == B_ARP && IS_ARP_PAGE(active_page) && !SYNTH_IS_DRUM(track_sel))   /* ARP again: ARP 2, RANDOM (1.2), EUCLID
                                              * (1.11), KEYS (1.12), and round */
        for (uint32_t i = 0; i < sizeof TABS_ARP; i++)
            if (TABS_ARP[i] == active_page) {
                arp_page = TABS_ARP[(i + 1u) % sizeof TABS_ARP];
                break;
            }
    if (k == B_ENV && IS_ENV_PAGE(active_page))   /* (0.58) ENV again: ENV 2 (SUSTAIN, CURVE) */
        env_page = active_page == PAGE_ENV ? PAGE_ENV_2 : PAGE_ENV;
    active_page = k == B_LFO  ? PAGE_MOD :
                  k == B_ENV  ? env_page :
                  k == B_GLO  ? glo_page :
                  k == B_ARP  ? (!SYNTH_IS_DRUM(track_sel) ? arp_page :   /* (1.2: a drum track has no arpeggiator:
                                              * RANDOM at once; 1.11: again EUCLID) */
                                 active_page == PAGE_RANDOM ? PAGE_EUCLID : PAGE_RANDOM) : fx_page;
    page_said();
    ui.redraw = 1;
}

/* (1.9) the open page's neighbours, e of them on, round: the tabs of its button (OCT-/+; GLO, FX or ARP held, SELECT).
 * HOME's: TEMPO and PATTERN, HOME before them; SONG only by HOME, as OCT-/+ delete and add its rows. 0: the page has none
 * (HOME's terricons, LFO's one page) */
static int pages_turn(int32_t e)
{
    uint32_t n, at;
    const uint8_t *l = tab_list(active_page, &n);
    if (active_page == PAGE_HOME || active_page == PAGE_SONG || (l && n < 2u) ||
        (IS_ARP_PAGE(active_page) && !IS_VARY_PAGE(active_page) && SYNTH_IS_DRUM(track_sel)))
        return 0;
    ui.patterns_until = ui.tracks_until = ui.clear_until = ui.splash_until = 0;
    if (!l) {
        n = sound_pages();
        sound_activate((uint32_t)(((int32_t)ui.sound_page[track_sel] + e % (int32_t)n + (int32_t)n) % (int32_t)n));
        page_said();
        return 1;
    }
    if (active_page == PAGE_PATTERN && e > 0) {
        app_say("SONG", "TAP HOME");
        return 1;
    }
    tab_count(active_page, &at);
    active_page = l[((int32_t)at + e % (int32_t)n + (int32_t)n) % (int32_t)n];
    if (IS_FX_PAGE(active_page)) fx_page = active_page;
    else if (IS_ARP_PAGE(active_page)) arp_page = SYNTH_IS_DRUM(track_sel) ? arp_page : active_page;
    else if (IS_ENV_PAGE(active_page)) env_page = active_page;
    else if (IS_HOME_PAGE(active_page)) home_page = active_page;
    else if (page_button(active_page) == B_GLO) glo_page = active_page;
    page_said();
    return 1;
}

/* the keys pressed as something other than notes (a preset slot, a pattern, a mute or a solo, a step or a track):
 * let go as such, whatever the mode is by then; no pressure sent, no chord */
static uint32_t keys_taken(void)
{
    return ui.key_preset | ui.key_pat | ui.key_mix | ui.key_step | ui.key_lock | ui.key_tap;
}

/* a key on TEMPO: a tap. The tempo is the last taps' (up to TAP_TAPS: four beats) average, from the third (two
 * beats alike: a tune played here by mistake sets nothing); a pause longer than TAP_GAP_MS starts a new count, a beat
 * a quarter longer or shorter than the last one, a new count from the last tap. Following a MIDI clock in, the clock
 * leads: no tap. */
static void tempo_tap(void)
{
    const uint32_t now = plat_ms();
    char t[12];
    if (seq.ext) {
        app_say("TEMPO", "MIDI CLOCK");
        return;
    }
    if (ui.tap_n && now - ui.tap_at[ui.tap_n - 1u] < TAP_MIN_MS)
        return;
    if (ui.tap_n && now - ui.tap_at[ui.tap_n - 1u] > TAP_GAP_MS)
        ui.tap_n = 0;
    if (ui.tap_n >= 2u) {
        const uint32_t last = ui.tap_at[ui.tap_n - 1u] - ui.tap_at[ui.tap_n - 2u], beat = now - ui.tap_at[ui.tap_n - 1u];
        if (beat * 4u > last * 5u || beat * 5u < last * 4u) {
            ui.tap_at[0] = ui.tap_at[ui.tap_n - 1u];
            ui.tap_n = 1;
        }
    }
    if (ui.tap_n == TAP_TAPS) {              /* (the oldest out) */
        for (uint32_t i = 1; i < TAP_TAPS; i++)
            ui.tap_at[i - 1u] = ui.tap_at[i];
        ui.tap_n--;
    }
    ui.tap_at[ui.tap_n++] = now;
    if (ui.tap_n < 3u) {
        app_say("TAP", "AGAIN");
        return;
    }
    const uint32_t span = now - ui.tap_at[0], beats = ui.tap_n - 1u;
    const uint32_t bpm = span ? (60000u * beats + span / 2u) / span : SEQ_BPM_MAX;
    tempo_put((int32_t)bpm);
    set_dirty = 1;
    ui.turned_at[EN_K1] = now;               /* (TEMPO's knob lit, easing to it, as turned) */
    ui.redraw = 1;
    int_text(seq.bpm, t);
    app_say("TAP TEMPO", t);
}

/* the page of steps the white keys stand for with SEQ or EDIT held: the one shown in step mode; elsewhere (the
 * octave on OCT-/OCT+, the step page not shown) the first */
static uint32_t held_page(void)
{
    return ui.step_mode ? ui.view_page : 0u;
}

/* (1.12) the notes a key held plays (chord_notes'); 0: how many */
static uint32_t key_notes(uint32_t k, uint8_t *n)
{
    uint32_t c = 1;
    n[0] = ui.note[k];
    while (c < SEQ_NOTES && (n[c] = ui.more[k][c - 1u]) != 0u)
        c++;
    return c;
}

/* another of these keys plays it on the same track (out: and sent it on the same channel): two chords' note, its
 * note-off the last one's */
static int key_shared(uint32_t k, uint32_t note, uint32_t keys, int out)
{
    uint8_t n[SEQ_NOTES];
    for (uint32_t j = 0; j < NKEYS; j++)
        if (j != k && (keys >> j & 1u) && ui.key_track[j] == ui.key_track[k] &&
            (!out || ui.key_ch[j] == ui.key_ch[k]))   /* (1.16: GLO's channel turned with a key held) */
            for (uint32_t i = key_notes(j, n); i-- > 0;)
                if (n[i] == note)
                    return 1;
    return 0;
}

/* a key pressed: SAVE held, a preset slot; HOME held, a pattern (1..16); the mixer, a mute (white 1..8) or a solo
 * (black 1..8, 0.26.1); step mode, a step (white) or a track (black 1..8); else a note on the selected track */
static void key_down(uint32_t k)
{
    const uint32_t bit = 1u << k;
    const int w = key_index(WHITE_KEYS, 16, k), b = key_index(BLACK_KEYS, 11, k);
    if (ui.preset_down) {
        const int shown = ui.preset_shown;   /* a key before the slots are shown: shows them, saves nothing
                                              * (until 0.48 it saved, unseen) */
        ui.key_preset |= bit;
        ui.preset_used = ui.preset_shown = 1;
        ui.redraw = 1;
        if (w >= 0 && shown) {
            preset_save_slot(16u * ui.preset_page + (uint32_t)w);
            ui.preset_saved = 1;
        }
        else if (w >= 0)
            app_say("KEY AGAIN", "TO SAVE");
    } else if (ui.home_down) {
        ui.key_pat |= bit;
        ui.home_used = 1;
        ui.confirm = 0;                      /* (0.49: a pattern picked, CLEAR or PASTE asked no more) */
        if (w >= 0 && !chain.bn)             /* the first: that pattern, as before */
            pattern_pick(w);
        int have = 0;                        /* (0.41.1: each pattern once) */
        for (uint32_t i = 0; i < chain.bn; i++)
            have |= chain.build[i] == w;
        if (w >= 0 && chain.bn < CHAIN_MAX && !have) {   /* and the next ones after it: a chain, once HOME is
                                                          * let go */
            chain.build[chain.bn++] = (uint8_t)w;
            ui.redraw = 1;
        }
    } else if (ui.seq_down && w >= 0) {      /* SEQ held, a white key: that step the last, the LENGTH (0.54: on every
                                              * page; in step mode only until 0.53, the keys played elsewhere) */
        char t[8];
        const uint32_t s = held_page() * SEQ_PAGE + (uint32_t)w;
        ui.key_lock |= bit;
        ui.seq_used = 1;
        length_set((int32_t)s + 1);
        int_text((int32_t)s + 1, t);
        app_say("LENGTH", t);
    } else if (active_page == PAGE_LIVE || live_calls()) {   /* (1.14: FX held: LIVE's at once, from any page) */
        ui.key_mix |= bit;
        live_call();
        perf_key(w, b);
    } else if (ui.edit_down && w >= 0) {     /* EDIT held, a white key: that step's locks cleared */
        ui.key_lock |= bit;
        ui.edit_used = 1;
        lock_clear_step(held_page() * SEQ_PAGE + (uint32_t)w);
    } else if (active_page == PAGE_SONG) {   /* (1.5: in step mode too, as the mixer's) */
        ui.key_mix |= bit;
        song_key(w, b);
    } else if (IS_MIXER_PAGE(active_page)) {   /* (the other keys silent; 0.53 in step mode too: a step held as SEL
                                                * went down stays held) */
        ui.key_mix |= bit;
        if (w >= 0 && w < (int)SYNTH_TRACKS)
            mute_toggle((uint32_t)w);
        else if (b >= 0 && b < (int)SYNTH_TRACKS)
            solo_toggle((uint32_t)b);
    } else if (ui.step_mode) {               /* (0.53: on every page but the mixer's) */
        ui.key_step |= bit;
        if (w >= 0)
            step_key((uint32_t)w, 1);
        else if (b >= 0 && b < (int)SYNTH_TRACKS)
            track_select((uint32_t)b);
    } else if (active_page == PAGE_TEMPO) {  /* TEMPO: every key taps it (none plays) */
        ui.key_tap |= bit;
        tempo_tap();
    } else if (w < 0 && scale_keys()) {      /* (1.12) SCALE on: the black keys silent */
        ui.key_tap |= bit;
        app_say(SCALE_NAME[scale_type()], "WHITE KEYS ONLY");
    } else {                                 /* a note: key 0 is F3 (MIDI 53), the octave as it is now; (1.12) or the
                                              * scale's, and the chord on it */
        const int32_t note = scale_keys() ? clamp(key_note((uint32_t)w), 0, 127) : 53 + (int32_t)k + 12 * set.octave;
        uint8_t n[SEQ_NOTES];
        uint32_t h, all = 0;
        const uint32_t c = chord_notes(track_sel, note, n, &h);
        const uint32_t v = set.velocity_off ? FIXED_VELOCITY : touch_vel(k);   /* GLO VELOCITY: the keys', or fixed */
        FOR_TESTS(seen.vel[k] = (uint8_t)v;)
        ui.prs[k] = 0;
        ui.note[k] = (uint8_t)note;
        memcpy(ui.more[k], n + 1, sizeof ui.more[k]);
        ui.key_on |= bit;
        for (uint32_t i = 0; i < c; i++)
            all |= (uint32_t)n[i] << (8u * i);
        ui.last_key = (int32_t)k;
        ui.key_track[k] = track_sel;         /* (its note-off to the same track, whatever is selected then) */
        queue_key_event(SYNTH_EVENT_NOTE_ON, (int32_t)all, v | h << 8, track_sel);
        if (seq_arp_on(&seq, track_sel) || midi_out_ch(track_sel) < 0)   /* (0.34: the arp's notes go out, as it
                                                                          * plays them; 0.39: a track OFF, none) */
            ui.key_midi &= ~bit;
        else {
            ui.key_ch[k] = (uint8_t)midi_out_ch(track_sel);   /* its channel (GLO's MIDI) */
            for (uint32_t i = 0; i < c; i++)
                plat_midi_send(0x09u | (0x90u | ui.key_ch[k]) << 8 | (uint32_t)n[i] << 16 | v << 24, MIDI_OUT);
            ui.key_midi |= bit;
        }
        if (ui.rec && seq.playing) {         /* recording live: written as it plays */
            int32_t s = -1;
            uint32_t f = plat_lock();
            const live_at_t at = live_where();
            plat_unlock(f);
            for (uint32_t i = 0; i < c; i++)
                s = live_note(k, n[i], v, &at, plat_ms());
            if (h && s >= 0)
                chord_lock((uint32_t)s, (int32_t)h - 1);
        }
        if (!ui.chord_open) {                /* a chord: the notes held together, in the order they came */
            ui.chord_open = 1;
            ui.chord_n = 0;
            ui.chord_vel = (uint8_t)v;
        }
        ui.chord_h = (uint8_t)h;
        for (uint32_t i = 0; i < c; i++) {   /* (1.12: two keys' chords share notes) */
            uint32_t j = 0;
            while (c > 1u && j < ui.chord_n && ui.chord[j] != n[i])
                j++;
            if ((c == 1u || j == ui.chord_n) && ui.chord_n < SEQ_NOTES)
                ui.chord[ui.chord_n++] = n[i];
        }
    }
}

static void key_up(uint32_t k)
{
    const uint32_t bit = 1u << k;
    if (ui.key_lock & bit) {                 /* one whose step's locks were cleared (0.54: or a length set):
                                              * let go as such */
        ui.key_lock &= ~bit;
    } else if (ui.key_step & bit) {          /* (a step: let go as one) */
        const int w = key_index(WHITE_KEYS, 16, k);
        ui.key_step &= ~bit;
        if (w >= 0)
            step_key((uint32_t)w, 0);
    } else if (keys_taken() & bit) {
        if (ui.key_mix & bit)
            perf_unkey(key_index(WHITE_KEYS, 16, k));
        ui.key_preset &= ~bit;
        ui.key_pat &= ~bit;
        ui.key_mix &= ~bit;
        ui.key_tap &= ~bit;
    } else {
        uint8_t n[SEQ_NOTES];
        const uint32_t c = key_notes(k, n);
        uint32_t all = 0;
        ui.prs[k] = 0;
        for (uint32_t i = 0; i < c; i++) {
            if (!key_shared(k, n[i], ui.key_on, 0))
                all = all << 8 | n[i];
            if ((ui.key_midi & bit) && !key_shared(k, n[i], ui.key_midi, 1))
                plat_midi_send(0x08u | (0x80u | ui.key_ch[k]) << 8 | (uint32_t)n[i] << 16, MIDI_OUT);
        }
        if (all)
            queue_key_event(SYNTH_EVENT_NOTE_OFF, (int32_t)all, 0, ui.key_track[k]);
        ui.key_midi &= ~bit;
        ui.key_on &= ~bit;
        live_release(k, plat_ms());
    }
}

/* the keys: pressed, let go, a held note's pressure (out over MIDI; 0.76 its filter opened; not drawn); the chord done
 * once its notes are */
static void keys_input(uint32_t keys)
{
    for (uint32_t k = 0; k < NKEYS; k++) {
        const uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit))
            key_down(k);
        else if (!(keys & bit) && (ui.keys & bit))
            key_up(k);
        else if ((keys & bit) && !(keys_taken() & bit) && touch_pressure(k) != ui.prs[k]) {
            uint8_t n[SEQ_NOTES];
            ui.prs[k] = touch_pressure(k);
            for (uint32_t i = key_notes(k, n); i-- > 0;) {
                midi_poly_prs(ui.key_track[k], n[i], ui.prs[k]);   /* (0.76) its note's filter opened */
                if (ui.key_midi & bit)
                    plat_midi_send(0x0Au | (0xA0u | ui.key_ch[k]) << 8 | (uint32_t)n[i] << 16 |
                                   (uint32_t)ui.prs[k] << 24, MIDI_OUT);
            }
        }
    }
    if (ui.chord_open && !(keys & ~keys_taken())) {
        ui.chord_open = 0;
        chord_done();
    }
}
