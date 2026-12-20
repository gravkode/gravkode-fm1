/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* MIDI in and out: the notes recorded live, each track's channel, the notes held from MIDI, a message in played on
 * its track (the audio interrupt's), the notes out of a track whose channel changed.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

static volatile uint32_t midi_last, midi_last_port, midi_count;   /* the last message in (shown), and how many */
static volatile uint32_t midi_program;       /* a program change in, + 1 (0: none): the pattern (patterns()) */
/* MIDI in's notes to record live: the audio interrupt's queue, the main loop's to empty (rec_midi) */
#define REC_MIDI_N 32u
static volatile uint8_t rec_midi_on;     /* recording live: queue them */
static volatile uint16_t rec_midi_q[REC_MIDI_N];   /* note | velocity << 8 (0: off) */
static volatile uint32_t rec_midi_head, rec_midi_tail;

static void rec_midi_put(uint32_t note, uint32_t vel)   /* audio interrupt */
{
    if (!rec_midi_on || rec_midi_head - rec_midi_tail >= REC_MIDI_N)
        return;
    rec_midi_q[rec_midi_head % REC_MIDI_N] = (uint16_t)(note | vel << 8);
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

/* the notes in held (audio interrupt): where each went, so its note-off goes there too, whatever IN, a channel or the
 * track selected became meanwhile; bit 8 of to (MIDI_HELD_REC): recorded (into the track selected then) */
#define MIDI_HELD_N 32u
#define MIDI_HELD_REC (1u << SYNTH_TRACKS)
static uint8_t midi_held_ch[MIDI_HELD_N], midi_held_note[MIDI_HELD_N];
static uint16_t midi_held_to[MIDI_HELD_N];

static void midi_held_put(uint32_t ch, uint32_t note, uint32_t to)
{
    uint32_t free = MIDI_HELD_N;
    for (uint32_t i = 0; i < MIDI_HELD_N; i++) {
        if (midi_held_to[i] && midi_held_ch[i] == ch && midi_held_note[i] == note) {   /* (again: one note-off for both) */
            midi_held_to[i] |= (uint16_t)to;
            return;
        }
        if (!midi_held_to[i] && free == MIDI_HELD_N)
            free = i;
    }
    if (free < MIDI_HELD_N) {                /* (full: its note-off goes as a note would go then) */
        midi_held_ch[free] = (uint8_t)ch;
        midi_held_note[free] = (uint8_t)note;
        midi_held_to[free] = (uint16_t)to;
    }
}

static uint32_t midi_held_take(uint32_t ch, uint32_t note)
{
    for (uint32_t i = 0; i < MIDI_HELD_N; i++)
        if (midi_held_to[i] && midi_held_ch[i] == ch && midi_held_note[i] == note) {
            const uint32_t to = midi_held_to[i];
            midi_held_to[i] = 0;
            return to;
        }
    const uint32_t to = midi_in_tracks(ch);
    return to | (to >> track_sel & 1u ? MIDI_HELD_REC : 0u);
}

static void midi_in(void)                    /* audio interrupt: the packets that came in */
{
    uint32_t pkt;
    int port;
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
                    if (!seq_arp_note(&seq, t, (uint8_t)d1, (uint8_t)d2))
                        synth_track_note_on(&synth, t, (int32_t)d1, d2);
                }
            midi_held_put(ch, d1, to | (rec ? MIDI_HELD_REC : 0u));
            if (rec)
                rec_midi_put(d1, d2);
        }
        else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            const uint32_t to = midi_held_take(ch, d1);
            for (uint32_t t = 0; t < SYNTH_TRACKS; t++)
                if (to >> t & 1u && !seq_arp_note(&seq, t, (uint8_t)d1, 0))
                    synth_track_note_off(&synth, t, (int32_t)d1);
            if (to & MIDI_HELD_REC)
                rec_midi_put(d1, 0);
        }
        else if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu) {   /* clock, start, continue, stop: the
                                                                              * sequencer follows them (CLOCK IN) */
            if (!clock_in())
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
