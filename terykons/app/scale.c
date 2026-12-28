/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* (1.12) The keys' scale and chords (ARP's KEYS page): what a key plays, asked by the keys and the steps, and what the
 * audio interrupt needs of it.
 * SCALE, the song's: the white keys go up it from its ROOT, the black ones silent; a step's NOTE goes along it. What is
 * recorded already, a demo, MIDI in and the drum tracks stay as they are.
 * CHORD, each synth track's: a key plays a chord built on its note from the scale (SCALE OFF: a major one), or, POWER on,
 * of a shape of its own on any note. A voice a note, as many notes as the track has VOICES; the engines with chords of
 * their own (CHORDS, STRING MCH, CHIPTUNE) play it on one voice, their HARMONICS at the nearest of theirs: a step keeps
 * that as its lock, so an older Terykons plays it too.
 * (A part of app.c, included there in its order: one unit with the parts before it.) */

#define SC_MAJOR 0xAB5u                      /* a bit a semitone from the root */
#define SC_MINOR 0x5ADu
static const uint16_t SCALE_MASK[SCALES] = {SC_MAJOR, SC_MAJOR, SC_MINOR, 0x6AD, 0x5AB, 0xAD5, 0x6B5, 0x9AD, 0x295, 0x4A9,
                                            0x4E9};   /* (SCALE_NAME's order, keys_page.c; OFF: what a chord is built from) */

static __attribute__((noinline)) uint32_t bits_of(uint32_t m)   /* how many are set (the compiler's own: 60 bytes a place) */
{
    uint32_t n = 0;
    for (; m; m &= m - 1u)
        n++;
    return n;
}

static uint32_t scale_type(void) { return set.scale / 12u; }   /* 0 OFF */
static uint32_t scale_root(void) { return set.scale % 12u; }

static uint8_t *chord_byte(settings_t *s, uint32_t t) { return t < 2u ? &s->chord_12 : &s->chord_34; }   /* (S1..S4) */

static uint32_t chord_type(uint32_t t)       /* a track's CHORD, CH_* (a drum track's: OFF) */
{
    return SYNTH_IS_DRUM(t) ? 0u : *chord_byte(&set, t) >> (4u * (t & 1u)) & 15u;
}

static int chord_engine(uint32_t engine)     /* one with chords of its own, on its HARMONICS */
{
    return engine == GRAV_ENGINE_CHORDS || engine == GRAV_ENGINE_STRING_MACHINE || engine == GRAV_ENGINE_CHIPTUNE;
}

static int32_t degree_at(uint32_t mask, uint32_t d)   /* a scale's note d (from 0, on through the octaves), in semitones */
{
    const uint32_t n = bits_of(mask);
    const int32_t octave = 12 * (int32_t)(d / n);
    for (d %= n; d; d--)
        mask &= mask - 1u;
    return octave + __builtin_ctz(mask);
}

static uint32_t scale_place(int32_t note) { return (uint32_t)(note + 120 - (int32_t)scale_root()) % 12u; }

static int32_t scale_step(int32_t note, int32_t e)   /* e notes of the scale on */
{
    const int32_t d = e < 0 ? -1 : 1;
    for (int32_t to = note + d; e && to >= 0 && to <= 127; to += d)
        if (SCALE_MASK[scale_type()] >> scale_place(to) & 1u) {
            note = to;
            e -= d;
        }
    return note;
}

/* a chord on a note, the note first, then those that tell it best (fewer voices leave the last ones out): how many;
 * past it the note again. *in: the scale it is built from, a bit a semitone from the note */
static uint32_t chord_shape(uint32_t type, int32_t note, uint8_t *to, uint32_t *in)
{
    static const uint16_t DEGREES[CH_N] = {0, 0x42, 0x462, 0x862, 0x452, 0x43, 0x74, 0x42, 0x462, 0x862};   /* (4 bits each) */
    uint32_t mask = SCALE_MASK[scale_type()], at = 0, n = 1;
    if (!scale_type() || type >= CH_POWER)
        mask = type > CH_POWER ? SC_MINOR : SC_MAJOR;
    else {
        at = scale_place(note);
        if (bits_of(mask) != 7u)   /* (a scale of five or six: the chords of the seven it comes from) */
            mask = mask >> 4 & 1u ? SC_MAJOR : SC_MINOR;
    }
    const uint32_t from = bits_of(mask & ((1u << at) - 1u));
    for (uint32_t k = 0; k < SEQ_NOTES; k++)
        to[k] = (uint8_t)note;
    for (uint32_t d = DEGREES[type]; d; d >>= 4) {
        const int32_t v = note - (int32_t)at + degree_at(mask, from + (d & 15u));
        if (v <= 127)
            to[n++] = (uint8_t)v;
    }
    *in = (mask >> at | mask << (12u - at)) & 0xFFFu;
    return n;
}

/* the same on one voice: HARMONICS + 1 for the nearest of the engines' eleven chords (chord_bank.cc; they have no seventh
 * of a major chord, no diminished one): the fewest notes missing, the fifth the least missed, none from outside the
 * scale if it can be helped */
static uint32_t chord_harmonics(uint32_t type, int32_t note)
{
    static const uint16_t BANK[11] = {0x001, 0x081, 0x0A1, 0x089, 0x489, 0x40D, 0x429, 0x215, 0x815, 0x891, 0x091};
    uint8_t n[SEQ_NOTES];
    uint32_t in, want = 0, best = 0, least = ~0u;
    chord_shape(type, note, n, &in);
    for (uint32_t k = 0; k < SEQ_NOTES; k++)
        want |= 1u << (uint32_t)(n[k] - note) % 12u;
    for (uint32_t i = 0; i < 11u; i++) {
        uint32_t cost = 0;
        for (uint32_t s = 0; s < 12u; s++)
            if ((want ^ BANK[i]) >> s & 1u)
                cost += want >> s & 1u ? (s - 6u < 3u ? 1u : 3u) : in >> s & 1u ? 1u : 5u;
        if (cost < least) {
            least = cost;
            best = i;
        }
    }
    return (5000u * (2u * best + 1u) + 561u) / 1122u + 1u;   /* (the middle of its share of the knob) */
}

/* the audio interrupt's: a note on a track. With CHORD on, on one of those engines, its voices keep the chord they began
 * with (HARMONICS is the track's: the tail of the chord before would change with the next one) */
static void voice_chord(uint32_t t, int32_t note, uint32_t harmonics)
{
    const synth_track_t *k = &synth.track[t];
    for (uint32_t i = k->first; i < (uint32_t)k->first + k->count; i++)
        if (synth.voice[i].gate && synth.voice[i].note == note)
            synth.voice[i].chord = (uint8_t)harmonics;
}

static int chord_kept(uint32_t t)            /* (its engine now: a step's sound's, or its own) */
{
    const step_sound_t *o = snd_of(t);
    return chord_type(t) && chord_engine(o ? o->engine : *track_engine(t));
}

static void track_note_on(uint32_t t, int32_t note, uint32_t velocity)
{
    synth_track_note_on(&synth, t, note, velocity);
    const uint32_t kept = lock_seq[t].mask & ~slide[t].mask;   /* (a step's SLIDE goes on gliding) */
    voice_chord(t, note, chord_kept(t) && (kept >> SEQ_LK_OSC2 & 1u) ? lock_seq[t].val[SEQ_LK_OSC2] + 1u : 0u);
}

static void track_note_off(uint32_t t, int32_t note)
{
    const synth_voice_t *v = &synth.voice[synth.track[t].first % SYNTH_VOICES_MAX];
    const int32_t was = v->note;
    synth_track_note_off(&synth, t, note);
    if (v->note != was && chord_kept(t))     /* (MONO: back on a note held before: its chord again) */
        voice_chord(t, v->note, chord_harmonics(chord_type(t), v->note));
}

/* a key's chord on one voice, until the track's next step or note: its HARMONICS + 1; 0: none, a key's before it gone */
static uint8_t chord_key;                    /* the tracks whose lock on HARMONICS is a key's, a bit each */
static void key_chord(uint32_t t, uint32_t harmonics)
{
    const uint32_t bit = 1u << SEQ_LK_OSC2;
    if (harmonics) {
        slide[t].mask &= ~bit;
        lock_seq[t].val[SEQ_LK_OSC2] = (uint8_t)(harmonics - 1u);
        lock_seq[t].mask |= bit;
        chord_key |= (uint8_t)(1u << t);
    } else if (chord_key >> t & 1u) {
        lock_seq[t].mask &= ~bit;
        chord_key &= (uint8_t)~(1u << t);
    }
}
