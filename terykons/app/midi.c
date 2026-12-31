/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* MIDI in and out: the notes recorded live, each track's channel, the notes held from MIDI, a message in played on
 * its track (the audio interrupt's; 0.76 its control changes, pitch bend, pressure and sustain pedal too), the notes
 * out of a track whose channel changed.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static volatile uint32_t midi_last, midi_last_port, midi_count;   /* the last message in (shown), and how many */
static volatile uint32_t midi_program;       /* a program change in, + 1 (0: none): the pattern (patterns()) */
/* MIDI in's notes to record live: the audio interrupt's queue, the main loop's to empty (rec_midi) */
#define REC_MIDI_N 32u
static volatile uint8_t rec_midi_on;     /* recording live: queue them */
/* (1.15) where a note played now goes, as it is heard: the main loop writes it later, under a heavy pattern a frame of
 * up to 300 ms (until 1.14 to the step playing by then). ms: plat_ms, its low half */
typedef struct {
    int8_t step, micro;                  /* -1: none; its MICRO (GLO's QUANTIZE OFF; 0 ON) */
    uint8_t ahead, track, pattern;       /* 1: the step has not come yet */
} live_at_t;
static struct { live_at_t at; uint8_t note, vel; uint16_t ms; } rec_midi_q[REC_MIDI_N];   /* (vel 0: off) */
static volatile uint32_t rec_midi_head, rec_midi_tail;

static __attribute__((noinline)) live_at_t live_where(void)            /* the selected track's (the audio interrupt, or under plat_lock) */
{
    int ahead;
    int32_t micro = 0;
    const uint32_t t = track_sel;
    const int32_t s = seq_quantize(&seq, t, &ahead, quant_off() ? &micro : 0);
    return (live_at_t){(int8_t)s, (int8_t)micro, (uint8_t)ahead, (uint8_t)t, seq.pattern};
}

static __attribute__((noinline)) void rec_midi_put(uint32_t note, uint32_t vel)   /* audio interrupt */
{
    if (!rec_midi_on || rec_midi_head - rec_midi_tail >= REC_MIDI_N)
        return;
    const uint32_t i = rec_midi_head % REC_MIDI_N;
    if (vel)
        rec_midi_q[i].at = live_where();
    rec_midi_q[i].note = (uint8_t)note;
    rec_midi_q[i].vel = (uint8_t)vel;
    rec_midi_q[i].ms = (uint16_t)plat_ms();
    __asm__ volatile("" ::: "memory");       /* (whole before it counts) */
    rec_midi_head++;
}

/* GLO's MIDI: a track's channel (0..15; -1 OFF), and whether the clock goes out or is followed */
static int midi_out_ch(uint32_t track)
{
    const uint32_t c = set.midi_ch[track % SYNTH_TRACKS];
    return c ? (int)c - 1 : -1;
}

static int clock_out(void) { return set.midi_clock == CLOCK_OUT || set.midi_clock == CLOCK_BOTH; }
static int clock_in(void) { return set.midi_clock == CLOCK_IN || set.midi_clock == CLOCK_BOTH; }

/* the tracks a note in on channel ch plays (a bit each): IN SELECTED, the one selected; CHANNELS, every track on ch,
 * or (none on it) the one selected */
static uint32_t midi_in_tracks(uint32_t ch)
{
    uint32_t to = 0;
    if (set.midi_in == MIDI_IN_CHANNELS)
        for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
            if (set.midi_ch[t] == ch + 1u)
                to |= 1u << t;
    return to ? to : 1u << track_sel;
}

/* (0.76) MIDI in's controllers. A control change the FM-1 knows (MIDI_CC_NUM) is kept, its last value for each track
 * a note on its channel would play, for the main loop (midi_cc: the knobs' values are its); pitch bend and pressure
 * are heard at once, each track's own; the sustain pedal holds the notes let go under it, on its channel */
#define MIDI_CC_SLOTS 13u
static const uint8_t MIDI_CC_NUM[MIDI_CC_SLOTS] = {1, 7, 10, 16, 17, 18, 71, 72, 73, 74, 75, 76, 91};
static volatile uint8_t midi_cc_val[SYNTH_TRACKS][MIDI_CC_SLOTS];   /* each one's last value, 0..127 */
static volatile uint16_t midi_cc_new[SYNTH_TRACKS];   /* the ones come since the main loop took them, a bit each */
#define MIDI_BEND 2.0f                   /* pitch bend's range: +- 2 semitones */
static volatile float midi_bend[SYNTH_TRACKS];   /* each track's pitch bend, semitones */
static volatile uint8_t midi_prs[SYNTH_TRACKS];  /* its channel pressure, 0..127 */
static volatile uint16_t midi_prs_voice[SYNTH_POLY_VOICES];   /* each synth voice's note << 8 | that note's pressure
                                                               * (MIDI's polyphonic, or the FM-1's keys') */
static uint16_t midi_sus_ch;             /* the channels whose sustain pedal is down, a bit each */
static uint32_t midi_sel_was;            /* IN SELECTED: the track selected; another selected takes its bend, pressure */
/* (1.6.1) where bend and pressure came from: each track's channel + 1 (0: none), and each port's channels that sent
 * them or a pedal, a bit each; the ports whose computer has gone, for the audio interrupt (midi_ports) */
static uint8_t midi_ctl_from[SYNTH_TRACKS];
static uint16_t midi_ctl_ch[NPORTS];
static volatile uint32_t midi_lost;

/* a bend, a pressure or a pedal in on channel ch: the tracks it goes to. One it went to before and does not now (another
 * track selected, IN or a channel turned meanwhile) is let go: it stayed bent (audio interrupt) */
static uint32_t midi_ctl_tracks(uint32_t ch, uint32_t port)
{
    const uint32_t to = midi_in_tracks(ch);
    midi_ctl_ch[port % NPORTS] |= (uint16_t)(1u << ch);
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        if (to >> t & 1u)
            midi_ctl_from[t] = (uint8_t)(ch + 1u);
        else if (midi_ctl_from[t] == ch + 1u) {
            midi_ctl_from[t] = 0;
            midi_bend[t] = 0.0f;
            midi_prs[t] = 0;
        }
    return to;
}

/* a note's pressure (0..127) on track t: the voices playing it (audio interrupt, or the main loop for the keys) */
static void midi_poly_prs(uint32_t t, uint32_t note, uint32_t v)
{
    if (t >= SYNTH_S_TRACKS)
        return;
    const synth_track_t *k = &synth.track[t];
    for (uint32_t i = k->first; i < k->first + k->count && i < SYNTH_POLY_VOICES; i++)
        if (synth.voice[i].note == (int32_t)note)
            midi_prs_voice[i] = (uint16_t)(note << 8 | v);
}

/* a synth track's pressure, 0..1: its channel's, or the strongest of its notes held (the render's: the filter opened) */
static inline __attribute__((always_inline)) float midi_pressure(uint32_t t)
{
    uint32_t p = midi_prs[t];
    const synth_track_t *k = &synth.track[t];
    for (uint32_t i = k->first; i < k->first + k->count && i < SYNTH_POLY_VOICES; i++) {
        const uint32_t w = midi_prs_voice[i];
        if (synth.voice[i].gate && synth.voice[i].note == (int32_t)(w >> 8) && (w & 0x7Fu) > p)
            p = w & 0x7Fu;
    }
    return (float)p * (1.0f / 127.0f);
}

/* a key's note, or one in from MIDI, let go on track t (audio interrupt). (1.16) Its pressure goes with it: the next note
 * of the same pitch began with it, its filter open. And one the arp has, sounding by itself since before the arp was on
 * (the same pitch pressed again): the synth's too, or it stayed on */
static void note_let_go(uint32_t t, uint32_t note)
{
    if (t < SYNTH_S_TRACKS) {
        const synth_track_t *k = &synth.track[t];
        for (uint32_t i = k->first; i < k->first + k->count && i < SYNTH_POLY_VOICES; i++)
            if (midi_prs_voice[i] >> 8 == note)
                midi_prs_voice[i] = 0;
    }
    if (!seq_arp_note(&seq, t, (uint8_t)note, 0) || !seq_sounds(&seq, t, (uint8_t)note))
        track_note_off(t, (int32_t)note);
}

/* the notes in held (audio interrupt): where each went, so its note-off goes there too, whatever IN, a channel or the
 * track selected became meanwhile; bit 8 of to (MIDI_HELD_REC): recorded (into the track selected then); (0.76) bit
 * 9 (MIDI_HELD_SUS): let go, the sustain pedal holding it; (1.6.1) midi_held_ch: the channel | the port it came by << 4 */
#define MIDI_HELD_N 32u
#define MIDI_HELD_REC (1u << SYNTH_TRACKS)
#define MIDI_HELD_SUS (2u << SYNTH_TRACKS)
static uint8_t midi_held_ch[MIDI_HELD_N], midi_held_note[MIDI_HELD_N];
static uint16_t midi_held_to[MIDI_HELD_N];

static void midi_held_put(uint32_t ch, uint32_t port, uint32_t note, uint32_t to)
{
    uint32_t free = MIDI_HELD_N;
    for (uint32_t i = 0; i < MIDI_HELD_N; i++) {
        if (midi_held_to[i] && (midi_held_ch[i] & 15u) == ch && midi_held_note[i] == note) {   /* (again: one note-off for both;
                                              * 0.76 one the pedal held, held again) */
            midi_held_to[i] = (uint16_t)((midi_held_to[i] & ~MIDI_HELD_SUS) | to);
            midi_held_ch[i] = (uint8_t)(ch | port << 4);
            return;
        }
        if (!midi_held_to[i] && free == MIDI_HELD_N)
            free = i;
    }
    if (free < MIDI_HELD_N) {                /* (full: its note-off goes as a note would go then) */
        midi_held_ch[free] = (uint8_t)(ch | port << 4);
        midi_held_note[free] = (uint8_t)note;
        midi_held_to[free] = (uint16_t)to;
    }
}

static uint32_t midi_held_take(uint32_t ch, uint32_t note)
{
    for (uint32_t i = 0; i < MIDI_HELD_N; i++)
        if (midi_held_to[i] && (midi_held_ch[i] & 15u) == ch && midi_held_note[i] == note) {
            const uint32_t to = midi_held_to[i];
            midi_held_to[i] = 0;
            return to;
        }
    const uint32_t to = midi_in_tracks(ch);
    return to | (to >> track_sel & 1u ? MIDI_HELD_REC : 0u);
}

static void midi_note_off(uint32_t to, uint32_t note)   /* on the tracks of to, and recorded (audio interrupt) */
{
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        if (to >> t & 1u)
            note_let_go(t, note);
    if (to & MIDI_HELD_REC)
        rec_midi_put(note, 0);
}

static void midi_let_go(uint32_t i)          /* the note held at i (audio interrupt) */
{
    const uint32_t to = midi_held_to[i];
    midi_held_to[i] = 0;
    midi_note_off(to, midi_held_note[i]);
}

/* (0.76) channel ch's notes held let go (audio interrupt): those the sustain pedal holds, or (all) every one */
static void midi_release(uint32_t ch, int all)
{
    midi_sus_ch &= (uint16_t)~(1u << ch);
    for (uint32_t i = 0; i < MIDI_HELD_N; i++)
        if (midi_held_to[i] && (midi_held_ch[i] & 15u) == ch && (all || (midi_held_to[i] & MIDI_HELD_SUS)))
            midi_let_go(i);
}

static void midi_reset(uint32_t ch, uint32_t port)   /* channel ch's controllers at rest: bend, pressure, the pedal */
{
    const uint32_t to = midi_ctl_tracks(ch, port);
    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
        if (to >> t & 1u) {
            midi_bend[t] = 0.0f;
            midi_prs[t] = 0;
        }
    if (midi_sus_ch >> ch & 1u)
        midi_release(ch, 0);
}

/* (1.6.1) a port's computer gone (the cable out, Bluetooth dropped), its note-offs never to come: its notes held let
 * go, the controllers of its channels at rest (audio interrupt) */
static void midi_port_off(uint32_t port)
{
    for (uint32_t ch = 0; ch < 16u; ch++)
        if (midi_ctl_ch[port] >> ch & 1u)
            midi_reset(ch, port);
    midi_ctl_ch[port] = 0;
    for (uint32_t i = 0; i < MIDI_HELD_N; i++)
        if (midi_held_to[i] && midi_held_ch[i] >> 4 == port)
            midi_let_go(i);
}

static void midi_ports(void)                 /* the main loop: the computers there, over USB and Bluetooth */
{
    static uint32_t was;
    const uint32_t is = (plat_usb_alive() ? 1u << PORT_USB : 0u) | (plat_ble_connected() ? 1u << PORT_BLE : 0u);
    if (was & ~is) {
        const uint32_t f = plat_lock();
        midi_lost |= was & ~is;
        plat_unlock(f);
    }
    was = is;
}

static void midi_in(void)                    /* audio interrupt: the packets that came in */
{
    uint32_t pkt;
    int port;
    if (track_sel != midi_sel_was) {         /* (0.76) IN SELECTED: the track selected now bent and pressed as the
                                              * one before was, that one let go */
        const uint32_t w = midi_sel_was % SYNTH_TRACKS;
        if (set.midi_in == MIDI_IN_SELECTED ||   /* (1.6.1: CHANNELS too, from a channel that is no track's) */
            (midi_ctl_from[w] && midi_ctl_from[w] != set.midi_ch[w])) {
            midi_bend[track_sel] = midi_bend[w];
            midi_prs[track_sel] = midi_prs[w];
            midi_ctl_from[track_sel] = midi_ctl_from[w];
            midi_bend[w] = 0.0f;
            midi_prs[w] = 0;
            midi_ctl_from[w] = 0;
        }
        midi_sel_was = track_sel;
    }
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24, ch = st & 0x0Fu;
        if (st != 0xF8u && st != 0xFEu) {    /* (clock and active sensing would flood the screen) */
            midi_last = pkt;
            midi_last_port = (uint32_t)port;
            midi_count++;
        }
        if ((st & 0xF0u) == 0x90u && d2) {   /* the tracks IN gives it (or their arps); recording live: recorded, if
                                              * the track selected plays it */
            const uint32_t to = midi_in_tracks(ch), rec = to >> track_sel & 1u;
            synth_audio_mute = 0u;
            for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
                if (to >> t & 1u) {
                    if (!seq.playing) track_unlock(t);
                    pown_due(t);              /* (1.3: the pattern's own sound, if a tail kept the one before) */
                    if (!seq_arp_note(&seq, t, (uint8_t)d1, (uint8_t)d2)) {
                        unison_sync(t);       /* (1.7: its own UNISON, if a step's sound just let go: as a key's) */
                        key_chord(t, 0);      /* (1.12: no key's chord) */
                        track_note_on(t, (int32_t)d1, d2);
                    }
                }
            midi_held_put(ch, (uint32_t)port, d1, to | (rec ? MIDI_HELD_REC : 0u));
            if (rec)
                rec_midi_put(d1, d2);
        }
        else if (((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) && (midi_sus_ch >> ch & 1u)) {
            uint32_t i = 0;                  /* (0.76) the sustain pedal down: held on, its let-go recorded now */
            while (i < MIDI_HELD_N && !(midi_held_to[i] && (midi_held_ch[i] & 15u) == ch && midi_held_note[i] == d1))
                i++;
            if (i < MIDI_HELD_N) {
                if (midi_held_to[i] & MIDI_HELD_REC)
                    rec_midi_put(d1, 0);
                midi_held_to[i] = (uint16_t)((midi_held_to[i] & ~MIDI_HELD_REC) | MIDI_HELD_SUS);
            } else                           /* (not kept: let go now) */
                midi_note_off(midi_held_take(ch, d1), d1);
        }
        else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u)
            midi_note_off(midi_held_take(ch, d1), d1);
        else if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu) {   /* clock, start, continue, stop: the
                                                                              * sequencer follows them (CLOCK IN) */
            if (!clock_in() || seq.lk)       /* (1.6: Link leads) */
                continue;
            if (st == 0xF8u)
                seq_midi_clock(&seq);
            else if (st == 0xFCu)
                seq.want = SEQ_WANT_STOP;
            else
                seq_midi_start(&seq, st == 0xFBu);
        }
        else if ((st & 0xF0u) == 0xC0u)      /* program change, any channel: 0..15 a pattern */
            midi_program = d1 + 1u;
        else if ((st & 0xF0u) == 0xB0u) {    /* (0.76) a control change */
            const uint32_t v = d2 & 0x7Fu;
            if (d1 == 64u) {                 /* the sustain pedal: down at 64 and over */
                if (v >= 64u) {
                    midi_sus_ch |= (uint16_t)(1u << ch);
                    midi_ctl_ch[port] |= (uint16_t)(1u << ch);
                } else if (midi_sus_ch >> ch & 1u)
                    midi_release(ch, 0);
            } else if (d1 == 120u || d1 == 123u)     /* all sound off, all notes off: the channel's notes let go */
                midi_release(ch, 1);
            else if (d1 == 121u)             /* reset all controllers */
                midi_reset(ch, (uint32_t)port);
            else {
                uint32_t i = 0;
                while (i < MIDI_CC_SLOTS && MIDI_CC_NUM[i] != d1)
                    i++;
                if (i < MIDI_CC_SLOTS) {     /* (others: shown, not used) */
                    const uint32_t to = midi_in_tracks(ch);
                    for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
                        if (to >> t & 1u) {
                            midi_cc_val[t][i] = (uint8_t)v;
                            midi_cc_new[t] |= (uint16_t)(1u << i);
                        }
                }
            }
        }
        else if ((st & 0xF0u) == 0xE0u) {    /* (0.76) pitch bend, 14 bits (8192 the middle) */
            const float b = (float)((int32_t)(d1 | (d2 & 0x7Fu) << 7) - 8192) * (MIDI_BEND / 8192.0f);
            const uint32_t to = midi_ctl_tracks(ch, (uint32_t)port);
            for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
                if (to >> t & 1u)
                    midi_bend[t] = b;
        }
        else if ((st & 0xF0u) == 0xD0u) {    /* (0.76) channel pressure */
            const uint32_t to = midi_ctl_tracks(ch, (uint32_t)port);
            for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
                if (to >> t & 1u)
                    midi_prs[t] = (uint8_t)d1;
        }
        else if ((st & 0xF0u) == 0xA0u) {    /* (0.76) a note's pressure (polyphonic) */
            const uint32_t to = midi_in_tracks(ch);
            for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
                if (to >> t & 1u)
                    midi_poly_prs(t, d1, d2 & 0x7Fu);
        }
    }
    if (midi_lost) {                         /* (1.6.1: after what came before it went) */
        const uint32_t f = plat_lock(), lost = midi_lost;
        midi_lost = 0;
        plat_unlock(f);
        for (uint32_t p = 0; p < NPORTS; p++)
            if (lost >> p & 1u)
                midi_port_off(p);
    }
}

/* a track's channel changed with notes of it still out: those off, on the channel they went out on */
static void seq_midi_flush(uint32_t track)   /* audio interrupt */
{
    for (uint32_t at = 0; at < 16u; at++)
        for (uint32_t b = 0; b < 8u; b++)
            if (seq_midi_sent[track][at] >> b & 1u) {
                plat_midi_send(0x08u | (0x80u | seq_midi_ch[track]) << 8 | (at << 3 | b) << 16, MIDI_OUT);
                seq_midi_owed--;
            }
    memset(seq_midi_sent[track], 0, sizeof seq_midi_sent[track]);
}
