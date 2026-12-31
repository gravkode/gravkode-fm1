/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The track selected, step mode off, HOME's view; recording: a step's chord, a live note and its release, MIDI
 * in's notes recorded.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* SELECT, or a black key in step mode: the track the keys, MIDI in, PRESET, OSC, VOICES and the steps are for */
static void track_select(uint32_t t)
{
    if (t >= SYNTH_TRACKS)
        return;
    if (t != track_sel) {
        const uint32_t previous_page = active_page;
        const uint32_t previous_sound = ui.sound_page[track_sel];
        track_sel = (uint8_t)t;
        ui.step_held = -1;
        ui.roll_lo = 0xFF;
        ui.lock_held = 0;
        lock_hear();
        if (IS_SOUND_PAGE(previous_page)) {
            const uint32_t n = sound_pages(), own = n - (SYNTH_IS_DRUM(t) ? 1u : 1u + FLT_PAGES);   /* (past the
                                                                     * engine's own pages) */
            uint32_t page = previous_page == PAGE_OUTPUT ? n - 1u :
                            TAIL_BACK(previous_page) ?   /* (0.52 FILTER, FLT MOD; 0.71 CHARACTER, SUB; a drum: OSC) */
                                (SYNTH_IS_DRUM(t) ? 0u : n - TAIL_BACK(previous_page)) :
                            previous_page == PAGE_OSC || (!SYNTH_IS_DRUM(t) && (previous_page == PAGE_SHAPE ||
                                                                                previous_page == PAGE_CLICK)) ? 0u :
                            SYNTH_IS_DRUM(t) && previous_page != PAGE_CLICK ? 1u :   /* (a drum: SHAPE; 0.60 CLICK
                                                                                      * from a drum's) */
                            previous_sound < own ? previous_sound : own - 1u;
            sound_activate(page);
        }
    }
    if (!SYNTH_IS_DRUM(t) && (home_page == PAGE_SHAPE || home_page == PAGE_CLICK))   /* (SHAPE, CLICK: a drum's; a
                                                                                     * synth track's sound instead) */
        home_page = PAGE_OSC;
    if (!SYNTH_IS_DRUM(t) && (active_page == PAGE_SHAPE || active_page == PAGE_CLICK))
        active_page = PAGE_OSC;
    ui.tracks_until = plat_ms() + 1500u;
    ui.redraw = 1;
    app_say(TRACK_NAME[t], grav_engine_name(*track_engine(t)));
}

/* step mode off: the white keys play again, no step held */
static void step_mode_off(void)
{
    ui.step_mode = 0;
    ui.step_held = -1;
    ui.lock_held = 0;
    lock_hear();
}

/* HOME's own view: the terricons (SEQ's page, step mode off) */
static void show_home(void)
{
    step_mode_off();
    active_page = home_page = PAGE_HOME;
}

static void rec_step_say(void)               /* step recording: the step the next chord goes to */
{
    char a[16];
    a[0] = 0;
    text_num(a, "REC STEP ", ui.rec_pos + 1);
    app_say(a, "");
}

/* the keys let go of a chord: it is the next new step's, and with REC (stopped), it is written at rec_pos */
static void chord_done(void)
{
    ui.last_n = ui.chord_n;
    for (uint32_t k = 0; k < SEQ_NOTES; k++)
        ui.last_chord[k] = k < ui.chord_n ? ui.chord[k] : ui.chord[0];
    ui.last_vel = ui.chord_vel;
    ui.last_h = ui.chord_h;
    if (!ui.rec || seq.playing)              /* (recording live: written as they came, live_note) */
        return;
    if (ui.rec_pos >= TRK.length)            /* (0.63: another track picked, or LENGTH turned down, since: the
                                              * chord went to a step past the track's end, never played) */
        ui.rec_pos = 0;
    seq_step_t st = TRK.step[ui.rec_pos];
    st.on = 1;
    st.n = ui.last_n;
    for (uint32_t k = 0; k < SEQ_NOTES; k++)
        st.note[k] = ui.last_chord[k];
    st.vel = ui.last_vel;
    st.len = 1;
    uint32_t f = plat_lock();
    rec_keep();
    plat_unlock(f);
    step_write(ui.rec_pos, &st);
    if (chord_last())
        chord_lock(ui.rec_pos, (int32_t)chord_last() - 1);
    ui.rec_pos = (uint8_t)((ui.rec_pos + 1u) % TRK.length);
    ui.view_page = (uint8_t)(ui.rec_pos / SEQ_PAGE);
    rec_step_say();
}

/* live recording: REC while playing. A key's note goes to the selected track at once, quantized to its
 * nearest step (seq_quantize): the one playing if pressed in its first half, else the next, which then does not
 * play this time round (the note is heard already). (1.15) GLO's QUANTIZE OFF: how far from the step it was is the
 * step's MICRO; ON: none, one it had gone. The first note on a step replaces what was there; notes within
 * LIVE_CHORD_MS of it join it as a chord (up to four). Its velocity is the key's (or GLO's fixed one); its length,
 * how long the key is held, in steps (at least one). A drum track's: the drum's note, whatever the key. */
#define LIVE_CHORD_MS 60u
static int32_t live_note(uint32_t slot, int32_t note, uint32_t vel, const live_at_t *at, uint32_t now)   /* its step,
                                              * -1 none; at, now: where and when it was heard */
{
    const uint32_t t = at->track;
    if (ui.live_pattern != seq.pattern)      /* (1.6.1: another pattern's, still held: their steps are not here. Let go
                                              * after this note, they made its steps longer) */
        memset(ui.live_held, 0, sizeof ui.live_held);
    const uint8_t n8 = (uint8_t)(SYNTH_IS_DRUM(t) ? DRUM_NOTE[t - SYNTH_S_TRACKS] : clamp(note, 0, 127));
    const int chord = ui.rec_at && now - ui.rec_at < LIVE_CHORD_MS && ui.live_track == t &&
                      ui.live_pattern == seq.pattern;
    int full = 0;
    uint32_t f = plat_lock();
    const int32_t s = chord ? ui.live_step : at->step;
    if (s < 0 || at->pattern != seq.pattern || (uint32_t)s >= seq.pat.track[t].length) {
        plat_unlock(f);
        return -1;
    }
    rec_keep();
    seq_step_t *st = &seq.pat.track[t].step[s];
    if (chord && st->on) {                   /* a chord's further note */
        int there = 0;
        for (uint32_t i = 0; i < st->n && i < SEQ_NOTES; i++)
            there |= st->note[i] == n8;
        if (!there && st->n < SEQ_NOTES)
            st->note[st->n++] = n8;
    } else {                                 /* a step's first: it replaces what was there */
        st->on = 1;
        st->n = 1;
        for (uint32_t i = 0; i < SEQ_NOTES; i++)
            st->note[i] = n8;
        st->vel = (uint8_t)clamp((int32_t)vel, 1, 127);
        st->len = 1;
        uint32_t ratchet;
        seq_lock_time(&seq.pat, t, (uint32_t)s, &ratchet);
        full = seq_lock_set_time(&seq.pat, t, (uint32_t)s, at->micro, ratchet) < 0;
    }
    seq_heard(&seq, t, (uint32_t)s, chord ? ui.live_ahead && seq.step[t] != s : at->ahead);   /* (heard now: not again
                                              * as the step comes) */
    seq.edits++;
    plat_unlock(f);
    if (full)                                /* (on the step itself, then) */
        app_say("LOCKS", "FULL");
    if (!chord) {
        ui.rec_at = now ? now : 1u;
        ui.live_track = (uint8_t)t;
        ui.live_step = (uint8_t)s;
        ui.live_ahead = at->ahead;
        ui.live_pattern = seq.pattern;
    }
    ui.live_held[slot] = 1;
    ui.live_slot_step[slot] = (uint8_t)s;
    ui.live_slot_track[slot] = (uint8_t)t;
    ui.live_slot_note[slot] = (uint8_t)clamp(note, 0, 127);
    ui.live_slot_at[slot] = now;
    return s;
}

static void live_release(uint32_t slot, uint32_t now)   /* a note recorded live let go (at now): its step's length, as
                                              * long as it was held */
{
    if (!ui.live_held[slot])
        return;
    ui.live_held[slot] = 0;
    if (ui.live_pattern != seq.pattern)      /* (another pattern came in meanwhile) */
        return;
    /* (0.63: the track's own step, SPEED's; a 16th before, so a note held a step of a track at 1/4 was written four
     * steps long, and played a bar) */
    const uint32_t step_ms = 15000u * seq_track_div(&seq.pat, ui.live_slot_track[slot]) /
                             (seq_bpm(&seq) ? seq_bpm(&seq) : 120u);
    const uint32_t len = (uint32_t)clamp((int32_t)((now - ui.live_slot_at[slot] + step_ms / 2u) / step_ms), 1,
                                         (int32_t)SEQ_STEPS);
    uint32_t f = plat_lock();
    seq_step_t *st = &seq.pat.track[ui.live_slot_track[slot]].step[ui.live_slot_step[slot]];
    if (st->on && len > st->len) {           /* (a chord: its longest) */
        st->len = (uint8_t)len;
        seq.edits++;
    }
    plat_unlock(f);
}

/* MIDI in's notes while recording live (rec_midi_on): queued by the audio interrupt (midi_in), recorded here as
 * the keys' are, each in a slot of its own (NKEYS on) until its note-off */
static void rec_midi(void)
{
    while (rec_midi_tail != rec_midi_head) {
        const uint32_t i0 = rec_midi_tail % REC_MIDI_N, note = rec_midi_q[i0].note, vel = rec_midi_q[i0].vel;
        const live_at_t at = rec_midi_q[i0].at;
        uint32_t now = plat_ms();
        now -= (uint16_t)(now - rec_midi_q[i0].ms);   /* (when it came) */
        __asm__ volatile("" ::: "memory");
        rec_midi_tail++;
        uint32_t slot = LIVE_SLOTS;
        for (uint32_t i = NKEYS; i < LIVE_SLOTS; i++)
            if (ui.live_held[i] && ui.live_slot_note[i] == note)
                slot = i;
        if (vel) {
            if (slot < LIVE_SLOTS)           /* (on again before its off: that one let go first) */
                live_release(slot, now);
            for (slot = NKEYS; slot < LIVE_SLOTS && ui.live_held[slot]; slot++) {}
            if (slot < LIVE_SLOTS && ui.rec && seq.playing)
                live_note(slot, (int32_t)note, vel, &at, now);
        } else if (slot < LIVE_SLOTS)
            live_release(slot, now);
    }
}
