/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The audio interrupt's side: a sequencer event to its voices and out over MIDI, the metronome's click, the
 * render (app_render: the block cut at the events' offsets, render_span), an overload, the mute while updating,
 * the panic.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

/* (0.62) the pattern's locks and sound of a track (on every step: SEQ_STEP_ALL), as each of its steps comes */
static void pattern_locks(uint32_t t)
{
    uint8_t v[SEQ_LK_PARAMS];
    const uint32_t m = seq_lock_mask_all(&seq.pat, t, v);
    for (uint32_t i = 0; i < SEQ_LK_PARAMS; i++)
        if (m >> i & 1u)
            lock_pat[t].val[i] = v[i];
    lock_pat[t].mask = m;
    uint32_t engine = 0;
    const int id = m >> SEQ_LK_SOUND & 1u ? seq_lock_sound(&seq.pat, t, SEQ_STEP_ALL, &engine) : -1;
    snd_pat[t] = id >= 0 ? (uint8_t)step_sound_find(engine, id, SYNTH_IS_DRUM(t)) : 0u;
}

/* (0.72) a synth track's UNISON as the sound it plays has it now (a step's, or its own): the voices its next note
 * takes; (1.8) and how many voices its engine may sound on at once */
static void unison_sync(uint32_t t)
{
    if (SYNTH_IS_DRUM(t))
        return;
    const step_sound_t *o = snd_of(t);
    synth.track[t].unison = (uint8_t)(1u + (o ? o->chr[PRESET_CHR_UNISON] : (uint32_t)trk_chr[t][PRESET_CHR_UNISON]) %
                                           PRESET_UNISONS);
    synth.track[t].most = GRAV_ENGINE_BIG(o ? o->engine : *track_engine(t)) ? GRAV_BIG_PLACES : SYNTH_POLY_VOICES;
}

/* a sequencer event, in the audio interrupt: to its track's voices, and out over MIDI (USB, and Bluetooth since
 * 0.63: MIDI_OUT) on the track's channel (GLO's MIDI, 0.39; OFF: none) while there is room, keeping room for the
 * note-offs owed */
static void seq_apply(const seq_event_t *e)
{
    const uint32_t bit = 1u << (e->note & 7u), at = e->note >> 3, track = e->track % SYNTH_TRACKS;
    switch (e->type) {
    case SEQ_EV_ON: {
        const int ch = midi_out_ch(track);
        synth_audio_mute = 0u;
        unison_sync(track);                  /* (0.72: the step's sound's, its locks just in) */
        track_note_on(track, e->note, e->vel);
        if ((uint8_t)(ch < 0 ? 0xFF : ch) != seq_midi_ch[track]) {   /* (its channel changed: the notes still out off
                                              * where they went. 0.63: a track with MIDI OFF, -1 against the 0xFF
                                              * kept for it, looked changed at every note: its 128 notes gone
                                              * through for nothing, in the audio interrupt) */
            seq_midi_flush(track);
            seq_midi_ch[track] = (uint8_t)(ch < 0 ? 0xFF : ch);
        }
        if (ch >= 0 && !(seq_midi_sent[track][at] & bit) && plat_midi_out_room(MIDI_OUT) > seq_midi_owed + 2u) {
            plat_midi_send(0x09u | (0x90u | (uint32_t)ch) << 8 | (uint32_t)e->note << 16 | (uint32_t)e->vel << 24,
                           MIDI_OUT);
            seq_midi_sent[track][at] |= (uint8_t)bit;
            seq_midi_owed++;
        }
        break;
    }
    case SEQ_EV_OFF:
        track_note_off(track, e->note);
        if (seq_midi_sent[track][at] & bit) {   /* (on the channel its note-on went out on) */
            plat_midi_send(0x08u | (0x80u | seq_midi_ch[track]) << 8 | (uint32_t)e->note << 16, MIDI_OUT);
            seq_midi_sent[track][at] &= (uint8_t)~bit;
            seq_midi_owed--;
        }
        break;
    case SEQ_EV_LOCK: {                      /* a step's locks (or none): the track's knobs until its next. (0.62) A
                                              * step with a note: its locks alone, as before (the pattern's under
                                              * them); one without: its locks over those playing (the note's kept). Its
                                              * SLIDE: the knobs it locks glide there from where they are */
        uint8_t v[SEQ_LK_PARAMS];
        const uint32_t full = seq_lock_mask(&seq.pat, track, e->note, v), m = full & ~LK_STEP_ONLY;
        const int note = e->vel != 0;
        const uint32_t sl = full >> SEQ_LK_SLIDE & 1u ? v[SEQ_LK_SLIDE] : 0u;
        lock_stale &= (uint8_t)~(1u << track);
        pown_due(track);                      /* (1.3) and the pattern's own sound and mixer */
        pattern_locks(track);
        if (sl && (m & LK_GLIDES)) {
            const uint32_t len = sl * seq_track_div(&seq.pat, track) * ((uint32_t)seq_step_q8(&seq) >> 8);
            for (uint32_t i = 0; i < SEQ_LK_PARAMS; i++)
                if ((m & LK_GLIDES) >> i & 1u) {
                    slide[track].from[i] = lock_now(track, i);
                    slide[track].pos[i] = 0;
                    slide[track].len[i] = len;
                }
            slide[track].mask = (note ? 0u : slide[track].mask) | (m & LK_GLIDES);
        } else
            slide[track].mask &= note ? 0u : ~m;
        for (uint32_t i = 0; i < SEQ_LK_PARAMS; i++)
            if (m >> i & 1u)
                lock_seq[track].val[i] = v[i];
        lock_seq[track].mask = note ? m : lock_seq[track].mask | m;
        if (note || m >> SEQ_LK_OSC2 & 1u)   /* (1.12: no key's chord any more) */
            chord_key &= (uint8_t)~(1u << track);
        if (m >> SEQ_LK_SOUND & 1u) {        /* its sound, if it is ready (else the track's own) */
            uint32_t engine = 0;
            const int id = seq_lock_sound(&seq.pat, track, e->note, &engine);
            snd_seq[track] = (uint8_t)step_sound_find(engine, id, SYNTH_IS_DRUM(track));
        } else if (note)
            snd_seq[track] = 0;
        break;
    }
    case SEQ_EV_CLOCK:
    case SEQ_EV_START:
    case SEQ_EV_STOP:
        if (clock_out() && plat_midi_out_room(MIDI_OUT) > seq_midi_owed) {   /* (GLO's MIDI: CLOCK OUT, 0.39) */
            const uint32_t st = e->type == SEQ_EV_CLOCK ? 0xF8u : e->type == SEQ_EV_START ? 0xFAu : 0xFCu;
            plat_midi_send(0x0Fu | st << 8, MIDI_OUT);
        }
        break;
    default:
        break;
    }
}

static void render_span(int32_t *lr, uint32_t n, uint32_t master_q12, const grav_fx_params_t *fx,
                        const sidechain_t *sc);

/* the metronome's click, while recording live (GLO's METRONOME): a sine of 1.6 kHz (the bar's first: 2.4 kHz,
 * louder) dying away over ~20 ms, 55 ms in all; made by a two-pole resonator, added after the effect and MASTER */
#define CLICK_SAMPLES 2400u
static struct {
    float y1, y2, c, env;                /* the resonator's last two, its 2 cos(w); the level */
    uint32_t left;                       /* samples still to come */
} click;
static volatile uint32_t clicks;         /* clicks begun (the tests) */

static void click_start(int accent)
{
    /* sin(w) and 2 cos(w), w = 2 pi f / 44100 */
    click.y1 = 0.0f;
    click.y2 = accent ? -0.33532f : -0.22599f;   /* y[-1] = 0, y[-2] = -sin(w): a sine from 0 */
    click.c = accent ? 1.88421f : 1.94826f;
    click.env = accent ? 0.30f : 0.18f;
    click.left = CLICK_SAMPLES;
    clicks++;
}

static void click_mix(int32_t *lr, uint32_t from, uint32_t to, uint32_t master_q12)
{
    const float gain = (float)master_q12 / 4096.0f * 8388607.0f;
    for (uint32_t i = from; i < to && click.left; i++, click.left--) {
        const float y = click.c * click.y1 - click.y2;
        click.y2 = click.y1;
        click.y1 = y;
        click.env *= 0.99887f;           /* (-1/e in 20 ms) */
        const int32_t v = (int32_t)(y * click.env * gain);
        for (uint32_t ch = 0; ch < 2u; ch++) {
            int32_t o = lr[2u * i + ch] + v;
            lr[2u * i + ch] = o > 8388607 ? 8388607 : o < -8388607 ? -8388607 : o;
        }
    }
}

static int track_ringing(uint32_t t)        /* (0.62) a voice of the track still sounding: held, or its envelope going;
                                              * (1.6.1) or rendered still: a drum with its own decay outlives it */
{
    for (uint32_t v = 0; v < SYNTH_VOICES_MAX; v++)
        if (synth.voice_track[v] == t && (synth.voice[v].env.stage != ENV_IDLE || !grav_engine.asleep[v]))
            return 1;
    return 0;
}

static void track_unlock(uint32_t t)         /* its steps' locks and sound gone: its own knobs and sound again */
{
    lock_seq[t].mask = lock_pat[t].mask = 0;
    snd_seq[t] = snd_pat[t] = 0;
    slide[t].mask = 0;
}

static void pattern_fx_in(void);

/* (1.4) the master bus as the engine takes it */
static grav_bus_t current_bus(void)
{
    const grav_bus_t bus = {
        .glue = bus_knob[BUS_GLUE], .attack = bus_knob[BUS_ATTACK], .release = bus_knob[BUS_RELEASE],
        .mix = bus_knob[BUS_MIX], .freq = bus_knob[BUS_FREQ],
        .band = {(int8_t)(bus_knob[BUS_LOW] - BUS_FLAT), (int8_t)(bus_knob[BUS_MID] - BUS_FLAT),
                 (int8_t)(bus_knob[BUS_HIGH] - BUS_FLAT)},
        .gain = bus_knob[BUS_GAIN]
    };
    return bus;
}

static grav_fx_params_t current_fx(void)
{
    const grav_fx_params_t fx = {
        .hall = perf_value(PF_HALL, fx_params[FX_HALL]) * 0.01f, .time = perf_value(PF_TIME, fx_params[FX_HALL_TIME]) * 0.01f,
        .tone = (float)fx_params[FX_TONE] * 0.01f, .diffuse = (float)fx_params[FX_DIFFUSE] * 0.01f,
        .mod = (float)fx_params[FX_MOD] * 0.01f, .echo = perf_value(PF_ECHO, fx_params[FX_ECHO]) * 0.01f,
        .feedback = perf_value(PF_FB, fx_params[FX_FEEDBACK]) * 0.01f, .echo_time = (uint8_t)fx_params[FX_ECHO_TIME],
        .drive = perf_value(PF_MASTER, master_color[0]) * 0.01f, .warmth = perf_value(PF_WARM, master_color[1]) * 0.01f,
        .blend = perf_value(PF_BLEND, master_color[2]) * 0.01f,
        .bus = current_bus(), .dj = fm_clampf(perf.delta[PF_DJ], -100.0f, 100.0f),
        .quality = (uint8_t)fx_quality, .bpm = (float)seq_bpm(&seq)
    };

    return fx;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    synth_event_t event;
    if (!seq.playing)                        /* stopped: the steps' locks gone, the tracks' own knobs (0.51: and
                                              * sounds); 0.62 once a track has rung out (a ringing step's tail kept
                                              * its sound), or a key plays it */
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            if ((lock_seq[t].mask || snd_seq[t] || lock_pat[t].mask || snd_pat[t]) && !track_ringing(t))
                track_unlock(t);
    for (uint32_t t = 0; t < SYNTH_TRACKS && lock_stale; t++)   /* (0.63) another pattern's: the same, playing */
        if ((lock_stale >> t & 1u) && !track_ringing(t)) {
            track_unlock(t);
            lock_stale &= (uint8_t)~(1u << t);
        }
    synth_moved(&synth);                     /* (1.3) the voices moved with a pattern, their tails out */
    for (uint32_t t = 0; t < SYNTH_TRACKS && pown_waiting(); t++)   /* (1.3) and its own sound and mixer */
        if ((pown_waiting() >> t & 1u) && !track_ringing(t))
            pown_due(t);
    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++) {   /* the arps, as the tracks' sounds have them */
        seq_arp_t *a = &seq.arp[t];
        a->rate = ARP_TICKS[arp_rate(t) % GRAV_ECHO_TIMES];
        a->octaves = (uint8_t)arp_octaves(t);
        a->gate = (uint8_t)arp_gate(t);
        a->hold = (uint8_t)arp_hold(t);
        a->mode = (uint8_t)arp_mode(t);
    }


    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)   /* (0.72) the keys' and MIDI's notes: each track's UNISON */
        unison_sync(t);
    while (synth_event_queue_pop(&synth_queue, &event)) {
        switch (event.type) {
        case SYNTH_EVENT_NOTE_ON:            /* (0.34: to the track's arp, if it is on) */
            synth_audio_mute = 0u;
            if (!seq.playing && event.track < SYNTH_TRACKS)   /* (0.62: a step's tail over: the key its own sound) */
                track_unlock(event.track);
            pown_due(event.track % SYNTH_TRACKS);   /* (1.3: the pattern's, if a tail kept the one before) */
            event.track %= SYNTH_TRACKS;
            key_chord(event.track, event.velocity >> 8);   /* (1.12) a chord on one voice */
            for (uint32_t c = (uint32_t)event.note; c; c >>= 8)   /* (1.12: a chord's notes, 8 bits each) */
                if (!seq_arp_note(&seq, event.track, (uint8_t)(c & 127u), (uint8_t)event.velocity)) {
                    unison_sync(event.track);   /* (0.72: its own sound's, if a step's just let go) */
                    track_note_on(event.track, (int32_t)(c & 127u), event.velocity & 127u);
                }
            break;
        case SYNTH_EVENT_NOTE_OFF:
            event.track %= SYNTH_TRACKS;
            for (uint32_t c = (uint32_t)event.note; c; c >>= 8)
                if (!seq_arp_note(&seq, event.track, (uint8_t)(c & 127u), 0))
                    track_note_off(event.track, (int32_t)(c & 127u));
            break;
        case SYNTH_EVENT_PANIC:
            synth_audio_mute = 1u;
            synth_panic(&synth);
            break;
        case SYNTH_EVENT_VOICES: {           /* GLO: the tracks' voices */
            uint8_t counts[SYNTH_S_TRACKS];
            for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
                counts[t] = set.trk_voices[t];   /* (1.3: as they are now: a pattern with its own may have come
                                              * in since the event) */
            synth_set_tracks(&synth, counts);
            break;
        }
        default:
            break;
        }
    }

    uint32_t emergency = synth_emergency_panic;
    if (emergency != synth_emergency_panic_seen) {
        synth_emergency_panic_seen = emergency;
        synth_audio_mute = 1u;
        synth_panic(&synth);
    }

    midi_in();

    perf_ramp(n);
    grav_fx_params_t fx = current_fx();

    /* the sequencer's events in this block: the sound rendered in spans between them, each applied where it falls
     * (on a 24-sample grid), not at the block's start */
    seq_event_t ev[SEQ_EVENTS];
    sidechain_t previous_sc[SYNTH_TRACKS];
    if (seq.next_ready) memcpy(previous_sc, seq.pat.sc, sizeof previous_sc);
    link_block(n);                           /* (1.6: Ableton Link leads) */
#ifdef PLAT_HOST
    const uint32_t count0 = seq.playing ? seq.count : 0u;
    const int32_t due0 = seq.playing ? seq.due_q8 : seq.start_q8;
#endif
    const uint32_t ne = PLAT_FAR(seq_block)(&seq, n, ev, SEQ_EVENTS);
#ifdef PLAT_HOST
    link_bar_check(count0, due0);
#endif
    uint32_t pos = 0, k = 0;
    {                                        /* (0.63) another pattern came in (a queued one, in this block): the
                                              * locks and sound each track has are the old one's. A track with a
                                              * step in the new one gets its own with it (the block's events,
                                              * below); one with none kept the old pattern's, its ALL locks and
                                              * sound too, for as long as the new one played */
        static uint8_t pattern_was;
        if (seq.pattern != pattern_was) {
            pattern_was = seq.pattern;
            lock_stale = 0xFFu;
        }
    }
#if PLAT_USB_CH_ALL
    uint32_t usb_run = 0;                    /* USB audio, recording: the mix and each track, apart (0.45: the
                                              * block fm1-base resamples to the computer's clock after the render) */
    int16_t *const usb_p = plat_usb_ch(0, &usb_run);
    int16_t *const trk = usb_p && usb_run >= n ? usb_p : 0;
#else
    int16_t *const trk = 0;
#endif
    /* Keep DEBUG comparable with the platform block time when events split it. */
    uint32_t syn0 = 0, syn1 = 0, effect = 0, wait = 0;
    while (pos < n) {
        /* A queued pattern brings its sends and tempo on its first step,
         * even if the UI is busy. Keep the previous mix until that point. */
        if (pos == seq.change_at) {
            pattern_fx_in();
            pown_change();                    /* (1.3: its own sounds and mixer, or the song's again) */
            perf_follow();                   /* (a LIVE scene keeps its own over the new pattern's effect) */
            fx = current_fx();
        }
        while (k < ne && ev[k].at <= pos)
            seq_apply(&ev[k++]);
        uint32_t j = k;                      /* the next that changes the sound (a note, a step's locks) ends
                                              * the span; MIDI's clock, start and stop and the metronome's beats go
                                              * out with the span after them (until 0.54 each split the render) */
        while (j < ne && ev[j].at < n && ev[j].type != SEQ_EV_ON && ev[j].type != SEQ_EV_OFF &&
               ev[j].type != SEQ_EV_LOCK)
            j++;
        uint32_t end = j < ne && ev[j].at < n ? ev[j].at : n;
        if (pos < seq.change_at && seq.change_at < end) end = seq.change_at;
        grav_usb_out = trk ? trk + GRAV_USB_CH * pos : 0;
        render_span(lr + 2u * pos, end - pos, master_q12, &fx,
                    pos < seq.change_at && seq.change_at < n ? previous_sc : seq.pat.sc);
        syn0 += grav_debug.voice_us[0];
        syn1 += grav_debug.voice_us[1];
        effect += grav_debug.fx_us;
        wait += grav_debug.wait_us;
        pos = end;
    }
    grav_debug.voice_us[0] = syn0;
    grav_debug.voice_us[1] = syn1;
    grav_debug.fx_us = effect;
    grav_debug.wait_us = wait;
    grav_usb_out = 0;
    while (k < ne)
        seq_apply(&ev[k++]);
    {                                        /* the metronome: a click sounding goes on; a beat begins another */
        uint32_t from = 0;
        for (uint32_t i = 0; i < ne; i++)
            if (ev[i].type == SEQ_EV_BEAT) {
                click_mix(lr, from, ev[i].at < n ? ev[i].at : n, master_q12);
                from = ev[i].at < n ? ev[i].at : n;
                click_start(ev[i].note);
            }
        click_mix(lr, from, n, master_q12);
    }

    if (synth_audio_mute || synth_ota_mute) {
        for (uint32_t i = 0; i < 2u * n; ++i)
            lr[i] = 0;
        if (trk)
            memset(trk, 0, GRAV_USB_CH * n * sizeof *trk);
    }
}

/* n samples of the voices (their LFO, the effect, MASTER), from where the last span left them */
/* the mixer's FILTER's cutoff (semitones on the notes' scale): below 50, LP from 17.6 kHz (49) down to 46 Hz
 * (0); above, HP from 22 Hz (51) up to 8.4 kHz (100) */
static inline __attribute__((always_inline)) float mix_cutoff(uint32_t v)
{
    return v < MIX_FLT_OFF ? 135.0f - (float)(MIX_FLT_OFF - v) * 2.1f : 15.0f + (float)(v - MIX_FLT_OFF) * 2.1f;
}

/* Glide the manual base value only. Modulation follows it in real time.
 * A lock, a step sound or a fresh attack always gets its exact value. */
static inline __attribute__((always_inline)) float manual_filter(float *state, float target, uint32_t n, int glide)
{
    float delta = target - *state;
    if (glide && (delta > 0.01f || delta < -0.01f))
        target = *state + delta * ((float)n / (float)(n + 300u));
    return *state = target;
}

static volatile uint8_t flt_running[SYNTH_TRACKS];   /* each track's filter as the render last ran it
                                                      * (GRAV_FLT_*, OFF: open, not run): the simulator's */

/* (1.8) in RAM: all of it runs at every span, and came from the flash anew each time */
static PLAT_RAM_CODE __attribute__((noinline)) void sounds_prepare(grav_sound_t *sound, uint32_t n, const sidechain_t *sc)
{
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++) {   /* each track's sound; a synth track's own LFO and envelope,
                                                     * its steps' locks over them (at each span: a lock heard from its
                                                     * step's note on) */
        PLAT_FAR(memcpy)(&sound[t].sc, &sc[t], sizeof sound[t].sc);
        const int drum = SYNTH_IS_DRUM(t);
        const uint32_t d = (t - SYNTH_S_TRACKS) % SYNTH_D_TRACKS;   /* (0.35: each knob as its steps lock it) */
        const step_sound_t *o = snd_of(t);   /* a step's sound: its knobs the track's, its locks over them */
        const int own_mod = !o || o->mod_set != PRESET_MOD;   /* (one with no LFO, envelope: the track's) */
        const int32_t osc0 = o ? o->osc[0] : osc_params[t][0], osc1 = o ? o->osc[1] : osc_params[t][1],
                      osc2 = o ? o->osc[2] : osc_params[t][2];
        float lfo_value = 0.0f;
        uint32_t lfo_dest = 4u;
        int32_t lfo_depth = 0;
        if (!drum) {
            const float depth = ram_lockedf(t, SEQ_LK_LFO_DEPTH, own_mod ? trk_mod[t][1] : o->lfo[1]);
            lfo_depth = (int32_t)(depth + 0.5f);
            lfo_set(&trk_lfo[t], 0.05f + ram_lockedf(t, SEQ_LK_LFO_RATE, own_mod ? trk_mod[t][0] : o->lfo[0]) * 0.1995f,
                    depth * 0.01f);
            lfo_value = lfo_process(&trk_lfo[t]);
            lfo_dest = lfo_destination(own_mod ? trk_mod[t][2] : o->lfo[2]);
            const int32_t sus = ram_locked(t, SEQ_LK_SUSTAIN, own_mod ? trk_env[t][PRESET_ENV_SUSTAIN] :
                                                                    o->env[PRESET_ENV_SUSTAIN]);   /* (0.58; 70 before) */
            const float span = ram_locked(t, SEQ_LK_RANGE, own_mod ? trk_env[t][PRESET_ENV_RANGE] : o->env[PRESET_ENV_RANGE])
                               ? 0.1f : 1.0f;   /* (0.59) RANGE SHORT: the times a tenth (env_ms) */
            synth_track_envelopes(&synth, t,
                                  (float)ram_locked(t, SEQ_LK_ATTACK, own_mod ? trk_env[t][0] : o->env[0]) * (0.02f * span),
                                  (float)ram_locked(t, SEQ_LK_DECAY, own_mod ? trk_env[t][1] : o->env[1]) * (0.02f * span),
                                  (float)sus / 100.0f,
                                  (float)ram_locked(t, SEQ_LK_RELEASE, own_mod ? trk_env[t][2] : o->env[2]) * (0.04f * span),
                                  ram_locked(t, SEQ_LK_CURVE, own_mod ? trk_env[t][PRESET_ENV_CURVE] : o->env[PRESET_ENV_CURVE]),
                                  44100.0f);
        } else                               /* (a drum's voice: its outer envelope as one came before) */
            synth_track_envelopes(&synth, t, (float)ENV_DEFAULT[0] * 0.02f, (float)ENV_DEFAULT[1] * 0.02f, 0.7f,
                                  (float)ENV_DEFAULT[2] * 0.04f, 0, 44100.0f);
        float timbre = perf_value(PF_TONE + t, ram_lockedf(t, SEQ_LK_OSC0, osc0)) * 0.01f;   /* (0.62: as it glides) */
        float morph = perf_value(PF_DECAY + t, ram_lockedf(t, SEQ_LK_OSC1, osc1)) * 0.01f;
        if (lfo_dest == 0 && !drum)
            timbre += lfo_value * 0.5f;
        else if (lfo_dest == 1 && !drum)
            morph += lfo_value * 0.5f;
        if (timbre < 0.0f) timbre = 0.0f;
        if (timbre > 1.0f) timbre = 1.0f;
        if (morph < 0.0f) morph = 0.0f;
        if (morph > 1.0f) morph = 1.0f;
        sound[t].sound_revision = sound_revision[t];
        sound[t].engine = o ? o->engine : *track_engine(t);
        sound[t].controls = o ? &o->controls : &set.controls[t];
        sound[t].pitch = (drum ? (ram_lockedf(t, SEQ_LK_TUNE, o ? o->tune : drum_tune[d]) - 50.0f) * 0.5f :
                          lfo_dest == 2u ? lfo_value * 2.0f : 0.0f) + midi_bend[t];   /* (0.76) MIDI's pitch bend */
        sound[t].timbre = timbre;            /* (a drum: TONE) */
        sound[t].morph = morph;              /* (a drum: DECAY) */
        sound[t].harmonics = ram_lockedf(t, SEQ_LK_OSC2, osc2) / 100.0f;
        if (lock_heard[t].mask >> SEQ_LK_OSC2 & 1u)   /* (1.12: a step held: its lock heard, not the chords kept) */
            for (uint32_t i = 0; i < SYNTH_POLY_VOICES; i++)
                if (synth.voice_track[i] == t)
                    synth.voice[i].chord = 0;
        sound[t].send = perf_value(PF_SEND + t, ram_lockedf(t, SEQ_LK_SEND, set.send[t])) * 0.01f;   /* the mixer's SEND */
        sound[t].pan = (perf_value(PF_PAN + t, ram_lockedf(t, SEQ_LK_PAN, set.pan[t])) - 50.0f) * 0.02f;   /* its PAN, -1 .. 1 */
        sound[t].width = t < SYNTH_S_TRACKS ? (float)set.width[t] * 0.01f : 0.0f;   /* (0.62) its WIDTH */
        {
            const uint32_t f = (uint32_t)ram_locked(t, SEQ_LK_MIX_FLT, set.mix_flt[t]);   /* the mixer's FILTER
                                                                                       * (0.53: locked too) */
            sound[t].mix_flt = f == MIX_FLT_OFF ? GRAV_FLT_OFF : f < MIX_FLT_OFF ? GRAV_FLT_LP : GRAV_FLT_HP;
            sound[t].mix_cut = mix_cutoff(f);
            sound[t].mix_damp = f == MIX_FLT_OFF ? 2.0f : 2.0f * PLAT_FAR(fm_exp2f)(-(float)ram_locked(t, SEQ_LK_MIX_RES, set.mix_res[t]) * 0.04f);   /* (Q
                                                                                       * 0.5 .. 8) */
        }
        {
            const float vol = perf_value(PF_VOL + t, ram_lockedf(t, SEQ_LK_VOL, set.vol[t]));
            sound[t].manual_gain = !((lock_heard[t].mask | lock_seq[t].mask | lock_pat[t].mask) &
                                     (1u << SEQ_LK_VOL));
            sound[t].gain = vol * vol * 0.0001f;   /* its fader, squared (100: 1, exactly) */
        }
        for (uint32_t i = 0; i < 3; i++)
            sound[t].shape[i] = drum ? ram_lockedf(t, SEQ_LK_SHAPE0 + i, o ? o->shape[i] : drum_shape[d][i]) * 0.01f :
                                       0.0f;
        sound[t].click[0] = drum ? ram_lockedf(t, SEQ_LK_CLICK, sound[t].controls->aux) * 0.01f : 0.0f;   /* (0.60:
                                       * a drum's CLICK and COLOR, kept in its controls' AUX and TUNE: unused before) */
        sound[t].click[1] = drum ? ram_lockedf(t, SEQ_LK_COLOR, sound[t].controls->tune) * 0.01f : 0.0f;
        if (drum && perf.delta[PF_DRIVE + t] != 0.0f) {
            const unsigned i = PLAT_FAR(grav_drum_kind)(sound[t].engine) == 0 ? 2 : 1;
            sound[t].shape[i] = perf_value(PF_DRIVE+t, sound[t].shape[i]*100.0f)*0.01f;
        }
        sound[t].flt_vel = 0.0f;
        sound[t].flt = GRAV_FLT_OFF;         /* a synth track's filter (a step's sound's its own), CUTOFF as its
                                              * steps lock it, the LFO on it; open (LP at the top, no envelope, no
                                              * LFO, no key tracking): not run, the sound as before */
        if (!drum) {
            volatile const int32_t *tf = trk_flt[t];
            static float cutoff[SYNTH_S_TRACKS], resonance[SYNTH_S_TRACKS];
            const uint32_t locks = lock_heard[t].mask | lock_seq[t].mask | lock_pat[t].mask | slide[t].mask;
            int glide = 0;
            const synth_track_t *track = &synth.track[t];
            for (uint32_t i = track->first; !o && i < track->first + track->count; i++) {
                if (synth.voice[i].strikes != grav_engine.strikes_seen[i]) {
                    glide = 0;
                    break;
                }
                glide |= synth.voice[i].env.stage != ENV_IDLE;
            }
            const float cutf = perf_value(PF_CUT+t, manual_filter(&cutoff[t], ram_lockedf(t, SEQ_LK_CUTOFF, o ? o->flt[PRESET_FLT_CUTOFF] : tf[PRESET_FLT_CUTOFF]),
                                             n, glide && !(locks & (1u << SEQ_LK_CUTOFF))));
            const int32_t type = ram_locked(t, SEQ_LK_FLT_TYPE, o ? flt_knob(o->flt[PRESET_FLT_TYPE], o->chr[PRESET_CHR_MODEL]) :
                                        flt_knob(tf[PRESET_FLT_TYPE], trk_chr[t][PRESET_CHR_MODEL]));   /* (0.53: all
                                              * of it locked too; 0.72 with the models: TYPE as its knob has it) */
            const int32_t env = ram_locked(t, SEQ_LK_ENV_AMT, o ? o->flt[PRESET_FLT_ENV] : tf[PRESET_FLT_ENV]) - 50;
            const int32_t key = ram_locked(t, SEQ_LK_KEY_TRACK, o ? o->flt[PRESET_FLT_KEY] : tf[PRESET_FLT_KEY]);
            const float res = perf_value(PF_RES+t, manual_filter(&resonance[t], ram_lockedf(t, SEQ_LK_RESONANCE,
                                            o ? o->flt[PRESET_FLT_RES] : tf[PRESET_FLT_RES]),
                                            n, glide && !(locks & (1u << SEQ_LK_RESONANCE))));
            const float vel = ram_lockedf(t, SEQ_LK_VEL, o ? o->vel : trk_vel[t]);   /* (0.62) VEL */
            const int lfo_on = lfo_dest == LFO_DEST_CUTOFF && lfo_depth > 0;
            if (type != 0 || cutf < 100.0f || env || key || lfo_on || vel > 0.0f) {
                const int32_t k = type < 0 ? 0 : type > (int32_t)FLT_KNOB_TYPES - 1 ? (int32_t)FLT_KNOB_TYPES - 1 : type;
                sound[t].flt = (uint8_t)(k < (int32_t)PRESET_FLT_TYPES ? GRAV_FLT_LP + k :
                                         GRAV_FLT_LADDER + k - (int32_t)PRESET_FLT_TYPES);
                /* CUTOFF 0..100: 15..135 on the notes' scale (20 Hz .. 19.9 kHz), the LFO +-4 octaves at its depth;
                 * ENV AMT +-50: +-8 octaves at the envelope's top; RESONANCE 0..100: Q 0.5 .. 32 */
                /* (0.62) VEL 0..100: the cutoff down by up to 4 octaves, a hard note's velocity lifting it back */
                /* (0.76) pressure (MIDI's, the keys'): up to 2 octaves up */
                sound[t].cutoff = 15.0f + cutf * 1.2f + (lfo_on ? lfo_value * 48.0f : 0.0f) - vel * 0.48f +
                                  24.0f * midi_pressure(t);
                sound[t].flt_env = (float)env * 1.92f;
                sound[t].flt_key = (float)key * 0.01f;
                sound[t].flt_vel = vel * 0.48f;
                sound[t].damp = 2.0f * PLAT_FAR(fm_exp2f)(-res * 0.06f);
            }
        }
        flt_running[t] = sound[t].flt;
        sound[t].drive = sound[t].sub = sound[t].drift = 0.0f;   /* (0.71) a synth track's CHARACTER and SUB (a step's
                                              * sound's its own; a drum track: none) */
        sound[t].drive_type = sound[t].sub_wave = sound[t].sub_oct = 0;
        sound[t].detune = sound[t].spread = 0.0f;   /* (0.72) UNISON's */
        if (!drum) {
            uint8_t c[PRESET_CHR_USED];
            for (uint32_t i = 0; i < PRESET_CHR_USED; i++)
                c[i] = o ? o->chr[i] : (uint8_t)trk_chr[t][i];
            sound[t].drive = perf_value(PF_DRIVE + t, (float)c[PRESET_CHR_DRIVE]) * 0.01f;
            sound[t].drive_type = c[PRESET_CHR_TYPE];
            sound[t].drift = (float)c[PRESET_CHR_DRIFT] * 0.01f;
            sound[t].sub = (float)c[PRESET_CHR_SUB] * 0.01f;
            sound[t].sub_wave = c[PRESET_CHR_WAVE];
            sound[t].sub_oct = c[PRESET_CHR_OCT];
            const float dt = (float)c[PRESET_CHR_DETUNE] * 0.01f;   /* (0.72) DETUNE: up to 50 cents at each end of
                                              * the stack, finer near 0 (25: 3 cents, 50: 12.5) */
            sound[t].detune = 0.5f * dt * dt;
            sound[t].spread = (float)c[PRESET_CHR_SPREAD] * 0.01f;
        }
    }
}

static void render_span(int32_t *lr, uint32_t n, uint32_t master_q12, const grav_fx_params_t *fx,
                        const sidechain_t *sc)
{
    grav_sound_t sound[SYNTH_TRACKS];
    PLAT_FAR(sounds_prepare)(sound, n, sc);
    grav_engine_render_tracks(&grav_engine, lr, n, &synth, master_q12, sound, 0.0f, fx);

    for (uint32_t t = 0; t < SYNTH_S_TRACKS; t++)
        lfo_advance(&trk_lfo[t], n);
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)   /* (0.62) the slides on: n samples further */
        if (slide[t].mask) {
            for (uint32_t bits = slide[t].mask; bits; bits &= bits - 1u) {
                const uint32_t i = (uint32_t)__builtin_ctz(bits);
                slide[t].pos[i] += n;
                if (slide[t].pos[i] >= slide[t].len[i])
                    slide[t].mask &= ~(1u << i);
            }
        }
}

/* the renders fell behind (device/audio_over.c, APP_OVERLOAD): the oldest voice sounding falls silent
 * rather than the sound breaking up; in the audio interrupt, after the render */
void app_overload(void)
{
    synth_shed(&synth);
    grav_debug.shed = synth.shed_count;
}

void app_ota_mute(int active)
{
    synth_ota_mute = active ? 1u : 0u;
}

void app_panic(void)
{
    synth_audio_mute = 1u;
    queue_key_event(SYNTH_EVENT_PANIC, 0, 0, 0);
}
